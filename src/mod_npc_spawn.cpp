/*
 * mod-npc-spawn
 * Copyright (C) 2026+ aditbaco
 * Released under the GNU AGPL v3 license.
 *
 * GM convenience commands that TEMPORARILY summon helper NPCs at the caster's
 * location (TempSummon, auto-despawns, never written to the `creature` table).
 *
 * Fully table-driven: command name, NPC entry, despawn time, required security
 * and an enable flag all live in the `mod_npc_spawn` world-DB table. Edit the
 * table and run `.npcspawn reload` to retarget/enable/disable existing commands
 * live; adding a brand-new command NAME requires a worldserver restart (command
 * names are registered once at startup, the AzerothCore way).
 */

#include "ScriptMgr.h"
#include "CommandScript.h"
#include "Chat.h"
#include "Configuration/Config.h"
#include "Player.h"
#include "Creature.h"
#include "TemporarySummon.h"
#include "DatabaseEnv.h"

#include <array>
#include <string>
#include <utility>
#include <vector>

using namespace Acore::ChatCommands;

namespace
{
    // Hard cap on how many distinct commands the table may register.
    constexpr std::size_t MAX_COMMANDS = 64;

    std::vector<std::string> g_names;            // stable storage for command names
    uint32      g_entry[MAX_COMMANDS]   = { 0 };
    uint32      g_despawn[MAX_COMMANDS] = { 0 };
    uint32      g_sec[MAX_COMMANDS]     = { 0 };
    bool        g_enabled[MAX_COMMANDS] = { false };
    std::size_t g_count                 = 0;

    bool DoSummon(ChatHandler* handler, std::size_t slot)
    {
        if (!sConfigMgr->GetOption<bool>("NpcSpawn.Enable", true))
        {
            handler->SendSysMessage("mod-npc-spawn is disabled (NpcSpawn.Enable = 0).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (slot >= g_count || !g_enabled[slot])
        {
            handler->SendSysMessage("This NPC spawn command is disabled.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* player = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!player)
        {
            handler->SendSysMessage("You must be in-game to use this command.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint32 secs = g_despawn[slot] ? g_despawn[slot] : 300;
        Creature* c = player->SummonCreature(g_entry[slot],
            player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(),
            player->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, secs * 1000);

        if (!c)
        {
            handler->PSendSysMessage("Failed to summon creature {}. Check that the entry exists in creature_template.", g_entry[slot]);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Temporarily summoned '{}' (entry {}) for {} seconds.", c->GetName(), g_entry[slot], secs);
        return true;
    }

    // One handler per slot; the slot index is baked in at compile time so the
    // command can find its row data without knowing its own name at runtime.
    template<std::size_t I>
    bool HandleSlot(ChatHandler* handler) { return DoSummon(handler, I); }

    using HandlerFn = bool(*)(ChatHandler*);

    template<std::size_t... I>
    constexpr std::array<HandlerFn, sizeof...(I)> MakeHandlers(std::index_sequence<I...>)
    {
        return { &HandleSlot<I>... };
    }

    std::array<HandlerFn, MAX_COMMANDS> g_handlers = MakeHandlers(std::make_index_sequence<MAX_COMMANDS>{});

    // initial = true: first load, registers slots. initial = false: live reload,
    // only updates entry/despawn/enabled for already-registered command names.
    void LoadTable(bool initial)
    {
        if (initial)
        {
            g_names.clear();
            g_names.reserve(MAX_COMMANDS);
            g_count = 0;
        }

        QueryResult result = WorldDatabase.Query(
            "SELECT `command`, `npc_entry`, `despawn_seconds`, `security`, `enabled` FROM `mod_npc_spawn` ORDER BY `command`");
        if (!result)
            return;

        do
        {
            Field* f       = result->Fetch();
            std::string cmd = f[0].Get<std::string>();
            uint32 entry    = f[1].Get<uint32>();
            uint32 despawn  = f[2].Get<uint32>();
            uint32 sec      = f[3].Get<uint8>();
            bool enabled    = f[4].Get<uint8>() != 0;

            if (initial)
            {
                if (g_count >= MAX_COMMANDS || cmd.empty())
                    continue;
                std::size_t i = g_count;
                g_names.push_back(cmd);
                g_entry[i]   = entry;
                g_despawn[i] = despawn;
                g_sec[i]     = sec;
                g_enabled[i] = enabled;
                ++g_count;
            }
            else
            {
                for (std::size_t i = 0; i < g_count; ++i)
                {
                    if (g_names[i] == cmd)
                    {
                        g_entry[i]   = entry;
                        g_despawn[i] = despawn;
                        g_enabled[i] = enabled;
                        break;
                    }
                }
            }
        } while (result->NextRow());
    }
}

class mod_npc_spawn_commandscript : public CommandScript
{
public:
    mod_npc_spawn_commandscript() : CommandScript("mod_npc_spawn_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable table;
        if (!table.empty())
            return table;

        LoadTable(true);

        static ChatCommandTable npcspawnSub =
        {
            { "reload", HandleReload, SEC_ADMINISTRATOR, Console::Yes },
            { "list",   HandleList,   SEC_ADMINISTRATOR, Console::Yes },
        };
        table.emplace_back("npcspawn", npcspawnSub);

        for (std::size_t i = 0; i < g_count; ++i)
            // Dereference the function pointer so it deduces to a function
            // reference (the form the ChatCommands signature-introspection needs).
            table.emplace_back(g_names[i].c_str(), *g_handlers[i], g_sec[i], Console::No);

        return table;
    }

    static bool HandleReload(ChatHandler* handler)
    {
        LoadTable(false);
        handler->SendSysMessage("mod-npc-spawn: reloaded npc_entry/despawn/enabled for existing commands. (New command names require a restart.)");
        return true;
    }

    static bool HandleList(ChatHandler* handler)
    {
        handler->PSendSysMessage("mod-npc-spawn: {} command(s) registered:", static_cast<uint32>(g_count));
        for (std::size_t i = 0; i < g_count; ++i)
            handler->PSendSysMessage(".{} -> entry {} ({}s){}", g_names[i], g_entry[i], g_despawn[i], g_enabled[i] ? "" : " [disabled]");
        return true;
    }
};

void Addmod_npc_spawnScripts()
{
    new mod_npc_spawn_commandscript();
}
