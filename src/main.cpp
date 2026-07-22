#include <notifications/notifications.h>
#include <wups.h>
#include <wups/config/WUPSConfigItemBoolean.h>
#include <wups/config/WUPSConfigItemMultipleValues.h>

#include "tcpgecko/TCPGeckoControl.hpp"
#include "tcpgecko/code_handler_mode.h"
#include "tcpgecko/install.h"
#include "tcpgecko/tcp_gecko.h"
#include "utils/exceptions.h"
#include "utils/logger.h"

WUPS_PLUGIN_NAME("TCPGecko Plugin");
WUPS_PLUGIN_DESCRIPTION("TCPGecko ported to an Aroma plugin");
WUPS_PLUGIN_VERSION("v1.2.0");
WUPS_PLUGIN_AUTHOR("Katope");
WUPS_PLUGIN_LICENSE("GPL-3.0-only");

WUPS_USE_WUT_DEVOPTAB();
WUPS_USE_STORAGE("TCPGecko_plugin");

ECodeHandlerMode code_handler_mode = CODE_HANDLER_MODE_GENERAL;

namespace {

namespace ConfigKey {
constexpr const char *EnableTCPGecko = "enableTCPGecko";
constexpr const char *CodeHandlerMode = "codeHandlerSwitching";
constexpr const char *EnableSDCheats = "enableSDCheats";
constexpr const char *CombineSDAndClientCheats = "applySDCheatsAndCheatCodesCombination";
constexpr const char *SerializeCodeHandler = "runCodeHandlerWithMutualExclusion";
constexpr const char *ThreadPriority = "tcpgeckoPriority";
} // namespace ConfigKey

bool tcpGeckoEnabled = true;
bool showConnectionWarning = false;

void logStorageError(const char *operation, const char *key, WUPSStorageError error) {
    DEBUG_FUNCTION_LINE_ERR("Failed to %s setting '%s': %s (%d)", operation, key,
                            WUPSStorageAPI_GetStatusStr(error), error);
}

void storeBooleanSetting(const char *key, bool value) {
    const WUPSStorageError error = WUPSStorageAPI_StoreBool(nullptr, key, value);
    if (error != WUPS_STORAGE_ERROR_SUCCESS) {
        logStorageError("store", key, error);
    }
}

void storeIntegerSetting(const char *key, int value) {
    const WUPSStorageError error = WUPSStorageAPI_StoreInt(nullptr, key, value);
    if (error != WUPS_STORAGE_ERROR_SUCCESS) {
        logStorageError("store", key, error);
    }
}

void loadBooleanSetting(const char *key, bool &value) {
    const WUPSStorageError error = WUPSStorageAPI_GetBool(nullptr, key, &value);
    if (error == WUPS_STORAGE_ERROR_NOT_FOUND) {
        storeBooleanSetting(key, value);
    } else if (error != WUPS_STORAGE_ERROR_SUCCESS) {
        logStorageError("load", key, error);
    }
}

void loadIntegerSetting(const char *key, int &value) {
    const WUPSStorageError error = WUPSStorageAPI_GetInt(nullptr, key, &value);
    if (error == WUPS_STORAGE_ERROR_NOT_FOUND) {
        storeIntegerSetting(key, value);
    } else if (error != WUPS_STORAGE_ERROR_SUCCESS) {
        logStorageError("load", key, error);
    }
}

void restartTCPGecko() {
    uninstall_tcpgecko();
    DEBUG_FUNCTION_LINE("Uninstalled TCPGecko");

    if (tcpGeckoEnabled) {
        install_tcpgecko();
        DEBUG_FUNCTION_LINE("Installed TCPGecko");
    }
}

unsigned int getPriorityOptionIndex() {
    switch (TCPGeckoThreadPriority) {
        case TCPGECKO_THREAD_PRIORITY_LOW:
            return 0;
        case TCPGECKO_THREAD_PRIORITY_NORMAL:
            return 1;
        case TCPGECKO_THREAD_PRIORITY_HIGH:
            return 2;
        case TCPGECKO_THREAD_PRIORITY_REAL_TIME:
            return 3;
        default:
            return 1;
    }
}

} // namespace

WUPSConfigAPICallbackStatus ConfigMenuOpenedCallback(WUPSConfigCategoryHandle root) {
    WUPSConfigCategoryHandle settings;
    WUPSConfigAPICreateCategoryOptionsV1 settingsOptions = {.name = "Settings"};
    if (WUPSConfigAPI_Category_Create(settingsOptions, &settings) != WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to create the settings category");
        return WUPSCONFIG_API_CALLBACK_RESULT_ERROR;
    }
    if (WUPSConfigAPI_Category_AddCategory(root, settings) != WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to add the settings category");
        return WUPSCONFIG_API_CALLBACK_RESULT_ERROR;
    }

    WUPSConfigItemBoolean_AddToCategory(
            settings, ConfigKey::EnableTCPGecko, "Enable TCPGecko", true, tcpGeckoEnabled,
            [](ConfigItemBoolean *, bool newValue) {
                if (isTCPGeckoConnecting()) {
                    showConnectionWarning = true;
                    return;
                }

                tcpGeckoEnabled = newValue;
                storeBooleanSetting(ConfigKey::EnableTCPGecko, tcpGeckoEnabled);
                restartTCPGecko();
            });

    ConfigItemMultipleValuesPair codeHandlerOptions[] = {
            {CODE_HANDLER_MODE_GENERAL, "General"},
            {CODE_HANDLER_MODE_LATEST, "Latest"},
    };
    WUPSConfigItemMultipleValues_AddToCategory(
            settings, ConfigKey::CodeHandlerMode, "Code Handler", 0,
            static_cast<unsigned int>(code_handler_mode), codeHandlerOptions, 2,
            [](ConfigItemMultipleValues *, unsigned int newValue) {
                if (isTCPGeckoConnecting()) {
                    showConnectionWarning = true;
                    return;
                }

                code_handler_mode = static_cast<ECodeHandlerMode>(newValue);
                storeIntegerSetting(ConfigKey::CodeHandlerMode, static_cast<int>(code_handler_mode));
                restartTCPGecko();
            });

    WUPSConfigItemBoolean_AddToCategory(
            settings, ConfigKey::EnableSDCheats, "Enable SD cheats", false, areSDCheatsEnabled,
            [](ConfigItemBoolean *, bool newValue) {
                areSDCheatsEnabled = newValue;
                storeBooleanSetting(ConfigKey::EnableSDCheats, areSDCheatsEnabled);
            });

    WUPSConfigItemBoolean_AddToCategory(
            settings, ConfigKey::CombineSDAndClientCheats, "Combine SD and client cheat codes", false,
            isApplySDCheatsAndCheatCodesCombination, [](ConfigItemBoolean *, bool newValue) {
                isApplySDCheatsAndCheatCodesCombination = newValue;
                storeBooleanSetting(ConfigKey::CombineSDAndClientCheats,
                                    isApplySDCheatsAndCheatCodesCombination);
            });

    WUPSConfigCategoryHandle advancedSettings;
    WUPSConfigAPICreateCategoryOptionsV1 advancedSettingsOptions = {.name = "Advanced Settings"};
    if (WUPSConfigAPI_Category_Create(advancedSettingsOptions, &advancedSettings) !=
        WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to create the advanced settings category");
        return WUPSCONFIG_API_CALLBACK_RESULT_ERROR;
    }
    if (WUPSConfigAPI_Category_AddCategory(root, advancedSettings) != WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to add the advanced settings category");
        return WUPSCONFIG_API_CALLBACK_RESULT_ERROR;
    }

    WUPSConfigItemBoolean_AddToCategory(
            advancedSettings, ConfigKey::SerializeCodeHandler, "Serialize assembly execution", true,
            isTCPGeckoMutexCodeHandlerEnable, [](ConfigItemBoolean *, bool newValue) {
                isTCPGeckoMutexCodeHandlerEnable = newValue;
                storeBooleanSetting(ConfigKey::SerializeCodeHandler, isTCPGeckoMutexCodeHandlerEnable);
            });

    ConfigItemMultipleValuesPair priorityOptions[] = {
            {TCPGECKO_THREAD_PRIORITY_LOW, "Low"},
            {TCPGECKO_THREAD_PRIORITY_NORMAL, "Normal"},
            {TCPGECKO_THREAD_PRIORITY_HIGH, "High"},
            {TCPGECKO_THREAD_PRIORITY_REAL_TIME, "Real-time"},
    };
    WUPSConfigItemMultipleValues_AddToCategory(
            advancedSettings, ConfigKey::ThreadPriority, "TCPGecko thread priority", 1,
            getPriorityOptionIndex(), priorityOptions, 4,
            [](ConfigItemMultipleValues *, unsigned int newValue) {
                TCPGeckoThreadPriority = static_cast<int>(newValue);
                storeIntegerSetting(ConfigKey::ThreadPriority, TCPGeckoThreadPriority);
            });

    return WUPSCONFIG_API_CALLBACK_RESULT_SUCCESS;
}

void ConfigMenuClosedCallback() {
    WUPSStorageAPI_SaveStorage(false);
    if (showConnectionWarning) {
        NotificationModule_AddErrorNotification(
                "Disconnect the TCPGecko client before changing this setting.");
        showConnectionWarning = false;
    }
}

INITIALIZE_PLUGIN() {
    NotificationModule_InitLibrary();
    initLogging();
    DEBUG_FUNCTION_LINE("Initializing TCPGecko Plugin");

    WUPSConfigAPIOptionsV1 configOptions = {.name = "TCPGecko Plugin"};
    if (WUPSConfigAPI_Init(configOptions, ConfigMenuOpenedCallback, ConfigMenuClosedCallback) !=
        WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to initialize the config API");
    }

    loadBooleanSetting(ConfigKey::EnableTCPGecko, tcpGeckoEnabled);

    int storedCodeHandlerMode = static_cast<int>(code_handler_mode);
    loadIntegerSetting(ConfigKey::CodeHandlerMode, storedCodeHandlerMode);
    if (storedCodeHandlerMode == CODE_HANDLER_MODE_GENERAL ||
        storedCodeHandlerMode == CODE_HANDLER_MODE_LATEST) {
        code_handler_mode = static_cast<ECodeHandlerMode>(storedCodeHandlerMode);
    }

    loadBooleanSetting(ConfigKey::EnableSDCheats, areSDCheatsEnabled);
    loadBooleanSetting(ConfigKey::CombineSDAndClientCheats,
                       isApplySDCheatsAndCheatCodesCombination);
    loadBooleanSetting(ConfigKey::SerializeCodeHandler, isTCPGeckoMutexCodeHandlerEnable);
    loadIntegerSetting(ConfigKey::ThreadPriority, TCPGeckoThreadPriority);

    WUPSStorageAPI_SaveStorage(false);
    deinitLogging();
}

DEINITIALIZE_PLUGIN() {
	uninstall_tcpgecko();
    NotificationModule_DeInitLibrary();
    DEBUG_FUNCTION_LINE("Deinitialized TCPGecko Plugin");
}

ON_APPLICATION_START() {
    InstallExceptionHandlers();
    initLogging();
    DEBUG_FUNCTION_LINE("Starting TCPGecko Plugin for the current application");

    if (tcpGeckoEnabled) {
        install_tcpgecko();
        DEBUG_FUNCTION_LINE("Installed TCPGecko");
    }
}

ON_APPLICATION_ENDS() {
	uninstall_tcpgecko();
    deinitLogging();
}

ON_APPLICATION_REQUESTS_EXIT() {
    DEBUG_FUNCTION_LINE_INFO("The current application requested exit");
	uninstall_tcpgecko();
}
