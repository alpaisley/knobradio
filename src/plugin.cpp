//
// knobradio - Lean X-Plane 12 plugin for Knobster radio control
// Controls COM1 active/standby via Knobster rotary encoder + button
//

#include <cstdint>
#include <cstring>

// X-Plane SDK
#include <XPLMPlugin.h>
#include <XPLMProcessing.h>
#include <XPLMDataAccess.h>
#include <XPLMUtilities.h>

// libknobster
#include "libknobster.h"

// ─── Constants ───────────────────────────────────────────────────────────────

// COM1 standby frequency in Hz (e.g. 118000 = 118.000 MHz)
// X-Plane stores COM frequencies as integer Hz * 1000 (i.e. kHz * 1)
// Actually stored as Hz: 118000000 = 118.000 MHz... but XPLM uses kHz units.
// sim/cockpit2/radios/actuators/com1_standby_frequency_hz_833 is in Hz/1000 (kHz*1000)
// We'll use the command-based approach which is simpler and safer.

static const char* CMD_COM1_COARSE_UP   = "sim/radios/stby_com1_coarse_up";
static const char* CMD_COM1_COARSE_DOWN = "sim/radios/stby_com1_coarse_down";
static const char* CMD_COM1_FINE_UP     = "sim/radios/stby_com1_fine_up_833";
static const char* CMD_COM1_FINE_DOWN   = "sim/radios/stby_com1_fine_down_833";
static const char* CMD_COM1_FLIP        = "sim/radios/com1_standy_flip";

// Flight loop interval: poll knobster every 10ms (-1 = every frame is wasteful)
static const float POLL_INTERVAL_SEC = 0.01f;

// ─── State ───────────────────────────────────────────────────────────────────

static struct Knobster* g_knobsters[8];
static struct Knobster* g_knobster = nullptr;
static int              g_nr_knobsters = 0;

static XPLMCommandRef g_cmd_coarse_up   = nullptr;
static XPLMCommandRef g_cmd_coarse_down = nullptr;
static XPLMCommandRef g_cmd_fine_up     = nullptr;
static XPLMCommandRef g_cmd_fine_down   = nullptr;
static XPLMCommandRef g_cmd_flip        = nullptr;

// ─── Helpers ─────────────────────────────────────────────────────────────────

static void log(const char* msg)
{
    XPLMDebugString("[knobradio] ");
    XPLMDebugString(msg);
    XPLMDebugString("\n");
}

static void fire(XPLMCommandRef cmd)
{
    if (!cmd) return;
    XPLMCommandOnce(cmd);
}

static bool try_connect()
{
    g_nr_knobsters = libknobster_scan(g_knobsters, 8);
    if (g_nr_knobsters < 1) {
        log("No Knobster found on USB scan");
        return false;
    }
    g_knobster = g_knobsters[0];
    if (libknobster_connect(g_knobster) != 0) {
        log("Failed to connect to Knobster");
        g_knobster = nullptr;
        return false;
    }
    log("Knobster connected");
    return true;
}

// ─── Flight loop callback ─────────────────────────────────────────────────────

static float flight_loop_cb(float, float, int, void*)
{
    // If we lost the knobster, try reconnecting every ~2 seconds
    if (!g_knobster) {
        static int retry = 0;
        if (++retry > 200) {          // 200 * 10ms = 2s
            retry = 0;
            try_connect();
        }
        return POLL_INTERVAL_SEC;
    }

    KnobsterEvent event;
    while ((event = libknobster_poll(g_knobster)) != KNOBSTER_EVENT_NO_EVENT) {
        switch (event) {
            case KNOBSTER_EVENT_DIAL_MAJOR_CW:
                fire(g_cmd_coarse_up);
                break;
            case KNOBSTER_EVENT_DIAL_MAJOR_CCW:
                fire(g_cmd_coarse_down);
                break;
            case KNOBSTER_EVENT_DIAL_MINOR_CW:
                fire(g_cmd_fine_up);
                break;
            case KNOBSTER_EVENT_DIAL_MINOR_CCW:
                fire(g_cmd_fine_down);
                break;
            case KNOBSTER_EVENT_BUTTON_RELEASED:
                fire(g_cmd_flip);
                break;
            case KNOBSTER_EVENT_ERROR_NO_RESPONSE:
            case KNOBSTER_EVENT_ERROR_TRANSFER:
                log("Knobster connection lost");
                libknobster_close(g_knobster);
                g_knobster = nullptr;
                return POLL_INTERVAL_SEC;
            default:
                break;
        }
    }

    return POLL_INTERVAL_SEC;
}

// ─── X-Plane plugin entry points ─────────────────────────────────────────────

PLUGIN_API int XPluginStart(char* name, char* sig, char* desc)
{
    strcpy(name, "KnobRadio");
    strcpy(sig,  "com.knobradio.plugin");
    strcpy(desc, "Lean Knobster radio control for X-Plane 12");

    // Cache command refs - these never change at runtime
    g_cmd_coarse_up   = XPLMFindCommand(CMD_COM1_COARSE_UP);
    g_cmd_coarse_down = XPLMFindCommand(CMD_COM1_COARSE_DOWN);
    g_cmd_fine_up     = XPLMFindCommand(CMD_COM1_FINE_UP);
    g_cmd_fine_down   = XPLMFindCommand(CMD_COM1_FINE_DOWN);
    g_cmd_flip        = XPLMFindCommand(CMD_COM1_FLIP);

    if (!g_cmd_coarse_up || !g_cmd_coarse_down ||
        !g_cmd_fine_up   || !g_cmd_fine_down   || !g_cmd_flip) {
        log("WARNING: One or more X-Plane commands not found - check SDK version");
    }

    try_connect();

    XPLMRegisterFlightLoopCallback(flight_loop_cb, POLL_INTERVAL_SEC, nullptr);

    log("Plugin started");
    return 1;
}

PLUGIN_API void XPluginStop()
{
    XPLMUnregisterFlightLoopCallback(flight_loop_cb, nullptr);

    if (g_knobster) {
        libknobster_close(g_knobster);
        g_knobster = nullptr;
    }

    log("Plugin stopped");
}

PLUGIN_API void XPluginDisable() {}
PLUGIN_API int  XPluginEnable()  { return 1; }
PLUGIN_API void XPluginReceiveMessage(XPLMPluginID, int, void*) {}