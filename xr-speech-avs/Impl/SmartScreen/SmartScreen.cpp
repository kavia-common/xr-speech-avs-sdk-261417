/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2022 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * Credit to Amazon SDK. Some code herein is obtained and modified from alexa/avs-device-sdk
 * which is under Copyright 2016-2019 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 * Licensed under the Apache License, Version 2.0"
 *
 * Copyright 2020 Metrological
 * Licensed under the Apache License, Version 2.0
 *
 */

#include "SmartScreen.h"

#include "ThunderLogger.h"
#include "ThunderVoiceHandler.h"

#include <acsdkAudioInputStream/AudioInputStreamFactory.h>
#include <acsdkAudioInputStream/CompatibleAudioFormat.h>
#include <acsdkAlerts/Storage/SQLiteAlertStorage.h>
#include <acsdkBluetooth/BasicDeviceConnectionRule.h>
#include <acsdkEqualizerImplementations/MiscDBEqualizerStorage.h>
#include <acsdkEqualizerImplementations/SDKConfigEqualizerConfiguration.h>
#include <acsdkNotifications/SQLiteNotificationsStorage.h>

#include <ACL/Transport/HTTP2TransportFactory.h>
#include <ACL/Transport/PostConnectSequencerFactory.h>
#include <APLClient/AplCoreEngineLogBridge.h>
#include <AVSCommon/AVS/Initialization/AlexaClientSDKInit.h>
#include <AVSCommon/AVS/Initialization/InitializationParametersBuilder.h>
#include <AVSCommon/SDKInterfaces/Storage/MiscStorageInterface.h>
#include <AVSCommon/Utils/LibcurlUtils/HttpPost.h>
#include <AVSCommon/Utils/LibcurlUtils/HTTPContentFetcherFactory.h>
#include <AVSCommon/Utils/LibcurlUtils/HttpPut.h>
#include <AVSCommon/Utils/LibcurlUtils/LibcurlHTTP2ConnectionFactory.h>
#include <AVSCommon/Utils/Logger/LoggerSinkManager.h>
#include <AVSCommon/Utils/Network/InternetConnectionMonitor.h>
#include <AVSCommon/Utils/UUIDGeneration/UUIDGeneration.h>
#include <AVSGatewayManager/AVSGatewayManager.h>
#include <AVSGatewayManager/Storage/AVSGatewayManagerStorage.h>
#include <Audio/AudioFactory.h>
#include <CapabilitiesDelegate/Storage/SQLiteCapabilitiesDelegateStorage.h>
//#include <CBLAuthDelegate/CBLAuthDelegate.h>
//#include <CBLAuthDelegate/SQLiteCBLAuthDelegateStorage.h>
#include <Communication/WebSocketServer.h>
#include <ContextManager/ContextManager.h>
#include <Settings/Storage/SQLiteDeviceSettingStorage.h>
#include <SQLiteStorage/SQLiteMiscStorage.h>
#include <SynchronizeStateSender/SynchronizeStateSenderFactory.h>

#include <SampleApp/GuiRenderer.h>
#include <IPCServerSampleApp/ExternalCapabilitiesBuilder.h>
//#include <SmartScreen/SampleApp/JsonUIManager.h>
#include <IPCServerSampleApp/LocaleAssetsManager.h>
#include <IPCServerSampleApp/SampleApplicationComponent.h>
#include <IPCServerSampleApp/SampleEqualizerModeController.h>
#include <IPCServerSampleApp/SmartScreenCaptionPresenter.h>

#include <IPCServerSampleApp/AlexaPresentation/APLRuntimeInterfaceImpl.h>
#include <IPCServerSampleApp/AlexaPresentation/APLRuntimePresentationAdapter.h>
#include <IPCServerSampleApp/GUI/TemplateRuntimePresentationAdapterBridge.h>

#include <acsdkAuthorization/AuthorizationManager.h>
#include <acsdkAuthorization/LWA/LWAAuthorizationAdapter.h>
#include <acsdkAuthorization/LWA/LWAAuthorizationStorage.h>
#include <acsdkAuthorizationInterfaces/AuthorizationManagerInterface.h>
#include <acsdkSampleApplicationCBLAuthRequester/SampleApplicationCBLAuthRequester.h>

#include <acsdk/SDKClient/SDKClientBuilder.h>
#include <DefaultClient/DefaultClientBuilder.h>

#include <acsdk/AlexaPresentationFeatureClient/AlexaPresentationFeatureClientBuilder.h>
#include <acsdk/PresentationOrchestratorFeatureClient/PresentationOrchestratorFeatureClientBuilder.h>
#include <acsdk/VisualCharacteristicsFeatureClient/VisualCharacteristicsFeatureClientBuilder.h>
#include <acsdk/VisualStateTrackerFeatureClient/VisualStateTrackerFeatureClientBuilder.h>
#include <InterruptModel/config/InterruptModelConfiguration.h>

//#define ENABLE_VIDEO_CONTROLLERS
//#define ENABLE_CAPTIONS


#ifdef ENABLE_VIDEO_CONTROLLERS
#include <acsdk/Sample/Endpoint/EndpointCapabilitiesBuilder.h>
#endif


#ifdef INPUT_CONTROLLER
#include <acsdk/Sample/Endpoint/InputControllerEndpointCapabilitiesBuilder.h>
#endif

#include <cctype>
#include <fstream>

namespace WPEFramework {
    using namespace alexaClientSDK;

#ifdef ENABLE_VIDEO_CONTROLLERS
    // Note: The video endpoint is a virtual endpoint for enabling Video capabilities like AlexaLauncher,
    // AlexaKeypadController, AlexaPlaybackController, AlexaSeekController, AlexaVideoRecorder, AlexaChannelController,
    // AlexaRecordController and AlexaRemoteVideoPlayer.

    /// The derived endpoint Id used in endpoint creation.
    static const char VIDEO_ENDPOINT_DERIVED_ENDPOINT_ID[] = "Video";

    /// The description of the endpoint.
    static const char VIDEO_ENDPOINT_DESCRIPTION[] = "Sample Video Description";

    /// The friendly name of the video endpoint. This is used in utterance.
    static const char VIDEO_ENDPOINT_FRIENDLY_NAME[] = "Video";

    /// The manufacturer of video endpoint.
    static const char VIDEO_ENDPOINT_MANUFACTURER_NAME[] = "Sample Manufacturer";

    /// The display category of the video endpoint.
    static const std::vector<std::string> VIDEO_ENDPOINT_DISPLAYCATEGORY({"OTHER"});

    /// The model of the video endpoint.
    static const char VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_MODEL[] = "Model1";

    /// Serial number of the video endpoint.
    static const char VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_SERIAL_NUMBER[] = "123456789";

    /// Firmware version number of the video endpoint.
    static const char VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_FIRMWARE_VERSION[] = "1.0";

    /// Software Version number of the video endpoint.
    static const char VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_SOFTWARE_VERSION[] = "1.0";

    /// The custom identifier of the video endpoint.
    static const char VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_CUSTOM_IDENTIFIER[] = "IPCServerSampleApp";
#endif  // ENABLE_VIDEO_CONTROLLERS

    // Alexa Client Config keys
    static const std::string SAMPLE_APP_CONFIG_KEY("sampleApp");
    static const std::string FIRMWARE_VERSION_KEY("firmwareVersion");
    static const std::string ENDPOINT_KEY("endpoint");

    static const std::string AUDIO_MEDIAPLAYER_POOL_SIZE_KEY("audioMediaPlayerPoolSize");
    static const unsigned int AUDIO_MEDIAPLAYER_POOL_SIZE_DEFAULT = 2;

    static const std::string WEBSOCKET_CERTIFICATE("websocketCertificate");
    static const std::string WEBSOCKET_PRIVATE_KEY("websocketPrivateKey");
    static const std::string WEBSOCKET_CERTIFICATE_AUTHORITY("websocketCertificateAuthority");
    static const std::string CONTENT_CACHE_REUSE_PERIOD_IN_SECONDS_KEY("contentCacheReusePeriodInSeconds");
    static const std::string DEFAULT_CONTENT_CACHE_REUSE_PERIOD_IN_SECONDS("600");
    static const std::string CONTENT_CACHE_MAX_SIZE_KEY("contentCacheMaxSize");
    static const std::string DEFAULT_CONTENT_CACHE_MAX_SIZE("50");
    static const std::string MAX_NUMBER_OF_CONCURRENT_DOWNLOAD_CONFIGURATION_KEY = "maxNumberOfConcurrentDownloads";
    static const int DEFAULT_MAX_NUMBER_OF_CONCURRENT_DOWNLOAD = 5;

    /// Misc Storage app component name.
    static const std::string MISC_STORAGE_APP_COMPONENT_NAME("IPCServerSampleApp");

    /// Misc Storage APL table name.
    static const std::string MISC_STORAGE_APL_TABLE_NAME("APL");

    /// Storage key name for APLMaxVersion entry.
    static const std::string APL_MAX_VERSION_DB_KEY("APLMaxVersion");

    /// The amount of audio data to keep in the ring buffer.
    static const std::chrono::seconds AMOUNT_OF_AUDIO_DATA_IN_BUFFER = std::chrono::seconds(15);

    // Share Data stream Configuraiton
    static const size_t MAX_READERS = 10;
    static const size_t WORD_SIZE = 2;
    static const unsigned int SAMPLE_RATE_HZ = 16000;
    static const unsigned int NUM_CHANNELS = 1;
    //static const std::chrono::seconds AMOUNT_OF_AUDIO_DATA_IN_BUFFER = std::chrono::seconds(15);
    static const size_t BUFFER_SIZE_IN_SAMPLES = (SAMPLE_RATE_HZ)*AMOUNT_OF_AUDIO_DATA_IN_BUFFER.count();

    // smart screein
    static const std::string WEBSOCKET_INTERFACE_KEY("websocketInterface");
    static const std::string WEBSOCKET_PORT_KEY("websocketPort");
    static const std::string DEFAULT_WEBSOCKET_INTERFACE = "127.0.0.1";
    static const int DEFAULT_WEBSOCKET_PORT = 8933;

    bool SmartScreen::Initialize()
    {

        XLOGD_DEBUG("Initializing AVSDevice...");

        bool status = true;

        XLOGD_DEBUG("logleve=%s,alexaclientconfig=%s,smartscreenconfig=%s", LOG_LEVEL, ALEXA_CLIENT_CONFIG, SMART_SCREEN_CONFIG);
        const std::string logLevel = LOG_LEVEL;
        if (logLevel.empty() == true) {
            XLOGD_ERROR("Missing log level");
            status = false;
        } else {
            status = InitSDKLogs(logLevel);
        }

        const std::string alexaClientConfig = ALEXA_CLIENT_CONFIG;
        if ((status == true) && (alexaClientConfig.empty() == true)) {
            XLOGD_ERROR("Missing AlexaClient config file");
            status = false;
        }

        const std::string smartScreenConfig = SMART_SCREEN_CONFIG;
        if ((status == true) && (smartScreenConfig.empty() == true)) {
            XLOGD_ERROR("Missing AlexaClient config file");
            status = false;
        }


        if (status == true) {
            status = Init(alexaClientConfig, smartScreenConfig);
        }
        return status;
    }

    bool SmartScreen::Init(const std::string alexaClientConfig, const std::string smartScreenConfig)
    {
        XLOGD_DEBUG(" AVS Init....");

        using namespace alexaClientSDK::sampleApplications::ipcServerSampleApp;
        using namespace alexaClientSDK::avsCommon::utils::mediaPlayer;
        using namespace alexaClientSDK::avsCommon::sdkInterfaces;

        auto jsonConfig = std::make_shared<std::vector<std::shared_ptr<std::istream>>>();
        auto configInFile = std::shared_ptr<std::ifstream>(new std::ifstream(alexaClientConfig));
        if (!configInFile->good()) {
            XLOGD_ERROR("Failed to read appConfig file filename");
            return false;
        }
        jsonConfig->push_back(configInFile);
        auto ssConfig = std::shared_ptr<std::ifstream>(new std::ifstream(smartScreenConfig));
        if (!ssConfig->good()) {
            XLOGD_ERROR("Failed to read smart screen appConfig file filename");
            return false;
        }
        jsonConfig->push_back(ssConfig);

        bool enableDucking = true;

        // Add the InterruptModel Configuration.
        jsonConfig->push_back(afml::interruptModel::InterruptModelConfiguration::getConfig(enableDucking));

        auto avsBuilder = alexaClientSDK::avsCommon::avs::initialization::InitializationParametersBuilder::create();
        avsBuilder->withJsonStreams(jsonConfig);
        if (!avsBuilder) {
            XLOGD_ERROR("createInitializeParamsFailed reason nullBuilder");
            return false;
        }
        auto params = avsBuilder->build();
        auto avsAppComponent =
            getComponent(std::move(params), m_shutdownRequiredList);
        auto avsAppFactory = alexaClientSDK::acsdkManufactory::Manufactory<
            std::shared_ptr<avsCommon::avs::initialization::AlexaClientSDKInit>,
            std::shared_ptr<avsCommon::sdkInterfaces::ContextManagerInterface>,
            std::shared_ptr<avsCommon::sdkInterfaces::LocaleAssetsManagerInterface>,
            std::shared_ptr<avsCommon::utils::configuration::ConfigurationNode>,
            std::shared_ptr<avsCommon::utils::DeviceInfo>,
            std::shared_ptr<alexaClientSDK::registrationManager::CustomerDataManagerInterface>,
            std::shared_ptr<avsCommon::utils::metrics::MetricRecorderInterface>,
            std::shared_ptr<cryptoInterfaces::CryptoFactoryInterface>,
            std::shared_ptr<cryptoInterfaces::KeyStoreInterface>>::create(avsAppComponent);

        auto metricRecorder = avsAppFactory->get<std::shared_ptr<avsCommon::utils::metrics::MetricRecorderInterface>>();

        m_sdkInit = avsAppFactory->get<std::shared_ptr<avsCommon::avs::initialization::AlexaClientSDKInit>>();
        if (!m_sdkInit) {
            XLOGD_ERROR("Failed to get SDKInit!");
            return false;
        }
        auto configEntry = avsAppFactory->get<std::shared_ptr<avsCommon::utils::configuration::ConfigurationNode>>();
        if (!configEntry) {
            XLOGD_ERROR("Failed to acquire the configuration");
            return false;
        }
        auto& appConfig = *configEntry;
        auto config = appConfig[SAMPLE_APP_CONFIG_KEY];

        auto httpFactory = std::make_shared<avsCommon::utils::libcurlUtils::HTTPContentFetcherFactory>();
        std::shared_ptr<alexaClientSDK::storage::sqliteStorage::SQLiteMiscStorage> miscStorage =
            alexaClientSDK::storage::sqliteStorage::SQLiteMiscStorage::create(appConfig);

        if (!miscStorage->isOpened() && !miscStorage->open()) {
            XLOGD_ERROR("openStorage : Couldn't open misc database. Creating.");

            if (!miscStorage->createDatabase()) {
                XLOGD_ERROR("openStorageFailed: Could not create misc database.");
                return false;
            }
        }

        std::shared_ptr<defaultClient::EqualizerRuntimeSetup> equalizerRuntimeSetup =
            std::make_shared<defaultClient::EqualizerRuntimeSetup>(false);

        bool equalizerEnabled = false;

        auto speakerInterface = createApplicationMediaPlayer(httpFactory, false, "SpeakMediaPlayer");
        if (!speakerInterface) {
            XLOGD_ERROR("Failed to create application media interfaces for speech!");
            return false;
        }
        m_speakMediaPlayer = speakerInterface->mediaPlayer;
        int poolSize = AUDIO_MEDIAPLAYER_POOL_SIZE_DEFAULT;
        config.getInt(AUDIO_MEDIAPLAYER_POOL_SIZE_KEY, &poolSize, AUDIO_MEDIAPLAYER_POOL_SIZE_DEFAULT);
        std::vector<std::shared_ptr<alexaClientSDK::avsCommon::sdkInterfaces::SpeakerInterface>> audioDevices;

        for (int index = 0; index < poolSize; index++) {
            auto audioMediaInterfaces =
                createApplicationMediaPlayer(httpFactory, equalizerEnabled, "AudioMediaPlayer");
            if (!audioMediaInterfaces) {
                XLOGD_ERROR("Failed to create application media interfaces for audio!");
                return false;
            }
            m_audioMediaPlayerPool.push_back(audioMediaInterfaces->mediaPlayer);
            audioDevices.push_back(audioMediaInterfaces->speaker);
        }

        avsCommon::utils::Optional<avsCommon::utils::mediaPlayer::Fingerprint> fingerprint =
            (*(m_audioMediaPlayerPool.begin()))->getFingerprint();
        auto appAudioPlayerFactory = std::unique_ptr<mediaPlayer::PooledMediaPlayerFactory>();

        if (fingerprint.hasValue()) {
            appAudioPlayerFactory =
                mediaPlayer::PooledMediaPlayerFactory::create(m_audioMediaPlayerPool, fingerprint.value());
        } else {
            appAudioPlayerFactory = mediaPlayer::PooledMediaPlayerFactory::create(m_audioMediaPlayerPool);
        }
        if (!appAudioPlayerFactory) {
            XLOGD_ERROR("Failed to create media player factory for content!");
            return false;
        }
        auto notificationInterface =
            createApplicationMediaPlayer(httpFactory, false, "NotificationsMediaPlayer");
        if (!notificationInterface) {
            XLOGD_ERROR("Failed to create application media interfaces for notifications!");
            return false;
        }
        m_notificationsMediaPlayer = notificationInterface->mediaPlayer;
        auto btInterface =
            createApplicationMediaPlayer(httpFactory, false, "BluetoothMediaPlayer");
        if (!btInterface) {
            XLOGD_ERROR("Failed to create application media interfaces for bluetooth!");
            return false;
        }
        m_bluetoothMediaPlayer = btInterface->mediaPlayer;
        auto rtInterface =
            createApplicationMediaPlayer(httpFactory, false, "RingtoneMediaPlayer");
        if (!rtInterface) {
            XLOGD_ERROR("Failed to create application media interfaces for ringtones!");
            return false;
        }
        m_ringtoneMediaPlayer = rtInterface->mediaPlayer;

        auto alertInterface = createApplicationMediaPlayer(httpFactory, false, "AlertsMediaPlayer");
        if (!alertInterface) {
            XLOGD_ERROR("Failed to create application media interfaces for alerts!");
            return false;
        }
        m_alertsMediaPlayer = alertInterface->mediaPlayer;
        auto appSystemAudioInterface =
            createApplicationMediaPlayer(httpFactory, false, "SystemSoundMediaPlayer");
        if (!appSystemAudioInterface) {
            XLOGD_ERROR("Failed to create application media interfaces for system sound player!");
            return false;
        }
        m_systemSoundMediaPlayer = appSystemAudioInterface->mediaPlayer;

        auto appAudioFactory = std::make_shared<alexaClientSDK::applicationUtilities::resources::audio::AudioFactory>();
        auto alertStorage =
            alexaClientSDK::acsdkAlerts::storage::SQLiteAlertStorage::create(appConfig, appAudioFactory->alerts(), metricRecorder);
        auto appMsgStorage = alexaClientSDK::certifiedSender::SQLiteMessageStorage::create(appConfig);
        auto appNotifStorage = alexaClientSDK::acsdkNotifications::SQLiteNotificationsStorage::create(appConfig);

        auto appDevSettingStorage = alexaClientSDK::settings::storage::SQLiteDeviceSettingStorage::create(appConfig);

        auto appLocaleManager = avsAppFactory->get<std::shared_ptr<avsCommon::sdkInterfaces::LocaleAssetsManagerInterface>>();
        if (!appLocaleManager) {
            XLOGD_ERROR("Failed to create Locale Assets Manager!");
            return false;
        }

        std::string APLVersion;
        std::string websocketInterface;
        appConfig.getString(WEBSOCKET_INTERFACE_KEY, &websocketInterface, DEFAULT_WEBSOCKET_INTERFACE);
        int websocketPortNumber;
        appConfig.getInt(WEBSOCKET_PORT_KEY, &websocketPortNumber, DEFAULT_WEBSOCKET_PORT);

#ifdef UWP_BUILD
        auto webSocketServer = std::make_shared<NullSocketServer>();
#else
        auto webSocketServer = std::make_shared<communication::WebSocketServer>(websocketInterface, websocketPortNumber);
#ifdef ENABLE_WEBSOCKET_SSL
        std::string sslCaFile;
        appConfig.getString(WEBSOCKET_CERTIFICATE_AUTHORITY, &sslCaFile);
        std::string sslCertificateFile;
        appConfig.getString(WEBSOCKET_CERTIFICATE, &sslCertificateFile);

        std::string sslPrivateKeyFile;
        appConfig.getString(WEBSOCKET_PRIVATE_KEY, &sslPrivateKeyFile);

        webSocketServer->setCertificateFile(sslCaFile, sslCertificateFile, sslPrivateKeyFile);
#endif  // ENABLE_WEBSOCKET_SSL

#endif  // UWP_BUILD

        auto appCustDataManager = avsAppFactory->get<std::shared_ptr<alexaClientSDK::registrationManager::CustomerDataManagerInterface>>();
        if (!appCustDataManager) {
            XLOGD_ERROR("Failed to get CustomerDataManager!");
            return false;
        }

        m_activityEventNotifier = gui::GUIActivityEventNotifier::create();
        auto ipcVersionManager = std::make_shared<ipc::IPCVersionManager>();

        /*
         * Creating the deviceInfo object
         */
        auto appDevInfo = avsAppFactory->get<std::shared_ptr<avsCommon::utils::DeviceInfo>>();
        if (!appDevInfo) {
            XLOGD_ERROR("Creation of DeviceInfo failed!");
            return false;
        }

        m_guiClient = gui::GUIClient::create(webSocketServer, appCustDataManager, ipcVersionManager, appDevInfo);
        if (!m_guiClient) {
            XLOGD_ERROR("Creation of GUIClient failed!");
            return false;
        }

        // Initialize the IPC router
        m_guiClient->initIPCRouter();

        std::string cachePeriodInSeconds;
        std::string maxCacheSize;

        appConfig.getString(
                CONTENT_CACHE_REUSE_PERIOD_IN_SECONDS_KEY,
                &cachePeriodInSeconds,
                DEFAULT_CONTENT_CACHE_REUSE_PERIOD_IN_SECONDS);
        appConfig.getString(CONTENT_CACHE_MAX_SIZE_KEY, &maxCacheSize, DEFAULT_CONTENT_CACHE_MAX_SIZE);
        auto appContDwlManager = std::make_shared<CachingDownloadManager>(
                httpFactory,
                std::stol(cachePeriodInSeconds),
                std::stol(maxCacheSize),
                miscStorage,
                appCustDataManager);

        int maxConcDwls;
        appConfig.getInt(
                MAX_NUMBER_OF_CONCURRENT_DOWNLOAD_CONFIGURATION_KEY,
                &maxConcDwls,
                DEFAULT_MAX_NUMBER_OF_CONCURRENT_DOWNLOAD);

        if (1 > maxConcDwls) {
            maxConcDwls = DEFAULT_MAX_NUMBER_OF_CONCURRENT_DOWNLOAD;
            XLOGD_ERROR("Invalid values for maxConcDwls");
        }
        auto aplParams = AplClientBridgeParameter{maxConcDwls};
        m_aplClientBridge = AplClientBridge::create(appContDwlManager, m_guiClient, aplParams);

        if (!m_aplClientBridge) {
            XLOGD_ERROR("aplclient bridge created!");
            return false;
        }

        APLVersion = m_aplClientBridge->getMaxAPLVersion();

        bool aplTableExists = false;
        if (!miscStorage->tableExists(MISC_STORAGE_APP_COMPONENT_NAME, MISC_STORAGE_APL_TABLE_NAME, &aplTableExists)) {
            XLOGD_ERROR("Could not get apl table information from misc database.");
            return false;
        }

        if (!aplTableExists) {
            XLOGD_ERROR("apl table doesn't exist");
            if (!miscStorage->createTable(
                        MISC_STORAGE_APP_COMPONENT_NAME,
                        MISC_STORAGE_APL_TABLE_NAME,
                        avsCommon::sdkInterfaces::storage::MiscStorageInterface::KeyType::STRING_KEY,
                        avsCommon::sdkInterfaces::storage::MiscStorageInterface::ValueType::STRING_VALUE)) {
                XLOGD_ERROR("openStorageFailed reason Could not create table, table: %d, component %d",MISC_STORAGE_APL_TABLE_NAME, MISC_STORAGE_APP_COMPONENT_NAME);
                return false;
            }
        }

        std::string APLDBVersion;
        if (!miscStorage->get(
                    MISC_STORAGE_APP_COMPONENT_NAME, MISC_STORAGE_APL_TABLE_NAME, APL_MAX_VERSION_DB_KEY, &APLDBVersion)) {
            XLOGD_ERROR("getAPLMaxVersionFromStorageFailed reason : storage failure");
        }
        //XLOGD_ERROR("APLDBVersion %s", APLDBVersion.c_str());
        if (APLDBVersion.empty()) {
            XLOGD_ERROR("no APL version saved reason: couldn't find saved APLDBVersion");
        }

        bool aplVersionChanged = false;
        if (APLVersion != APLDBVersion) {
            // Empty value does not constitute version change, and should not result in app reset.
            if (!APLDBVersion.empty()) {
                aplVersionChanged = true;
            }
            if (!miscStorage->put(
                        MISC_STORAGE_APP_COMPONENT_NAME, MISC_STORAGE_APL_TABLE_NAME, APL_MAX_VERSION_DB_KEY, APLVersion)) {
                XLOGD_ERROR("saveAPLMaxVersionInStorage : Could not set new value");
            } else {
                XLOGD_DEBUG("saveAPLMaxVersionInStorage : Succeeded");
            }
        }

        m_guiClient->setAplClientBridge(m_aplClientBridge, aplVersionChanged);
        //m_guiClient->setAplClientBridge(aplClientBridge);
        m_alexaCaptionIPCHandler = ipc::AlexaCaptionsHandler::create(m_guiClient->getIPCRouter(), miscStorage);

        auto captionPresenter = std::make_shared<alexaClientSDK::sampleApplications::ipcServerSampleApp::SmartScreenCaptionPresenter>(m_alexaCaptionIPCHandler);

        // Creating the UI component that observes various components and prints to the console accordingly.
        auto appUI = alexaClientSDK::sampleApplications::common::UIManager::create(appLocaleManager, appDevInfo);
        if (!appUI) {
            XLOGD_ERROR("Failed to get UIManager!");
            return false;
        }

        appUI->setUIAuthNotifier(m_guiClient);
        appUI->setUIStateAggregator(m_guiClient);

        auto cblAuthRequester = acsdkSampleApplicationCBLAuthRequester::SampleApplicationCBLAuthRequester::
            createCBLAuthorizationObserverInterface(appUI);
        if (!cblAuthRequester) {
            XLOGD_ERROR("Failed to initialize CBLAuthRequester");
            return false;
        }

        std::static_pointer_cast<acsdkSampleApplicationCBLAuthRequester::SampleApplicationCBLAuthRequester>(
                cblAuthRequester)
            ->setUIAuthNotifier(m_guiClient);

        alexaClientSDK::avsCommon::utils::uuidGeneration::setSalt(
                appDevInfo->getClientId() + appDevInfo->getDeviceSerialNumber());

        std::shared_ptr<avsCommon::sdkInterfaces::AuthDelegateInterface> delAuth;
        m_authManager = acsdkAuthorization::AuthorizationManager::create(miscStorage, appCustDataManager);
        if (!m_authManager) {
            XLOGD_ERROR("Failed to create AuthorizationManager!");
            return false;
        }

        m_shutdownRequiredList.push_back(m_authManager);
        delAuth = m_authManager;
        if (!delAuth) {
            XLOGD_ERROR("Creation of AuthDelegate failed!");
            return false;
        }

        auto appCDStorage =
            alexaClientSDK::capabilitiesDelegate::storage::SQLiteCapabilitiesDelegateStorage::create(appConfig);
        m_capabilitiesDelegate = alexaClientSDK::capabilitiesDelegate::CapabilitiesDelegate::create(
                delAuth, std::move(appCDStorage), appCustDataManager);
        if (!m_capabilitiesDelegate) {
            XLOGD_ERROR("Creation of CapabilitiesDelegate failed!");
            return false;
        }
        m_shutdownRequiredList.push_back(m_capabilitiesDelegate);
        delAuth->addAuthObserver(appUI);
        m_capabilitiesDelegate->addCapabilitiesObserver(appUI);

        int firmwareVersion = static_cast<int>(avsCommon::sdkInterfaces::softwareInfo::INVALID_FIRMWARE_VERSION);
        config.getInt(FIRMWARE_VERSION_KEY, &firmwareVersion, firmwareVersion);

        auto appICMonitor =
            avsCommon::utils::network::InternetConnectionMonitor::create(httpFactory);
        if (!appICMonitor) {
            XLOGD_ERROR("Failed to create InternetConnectionMonitor");
            return false;
        }

        auto appCtxtManager = avsAppFactory->get<std::shared_ptr<avsCommon::sdkInterfaces::ContextManagerInterface>>();
        if (!appCtxtManager) {
            XLOGD_ERROR("Creation of ContextManager failed.");
            return false;
        }
        auto appGWMStorage = avsGatewayManager::storage::AVSGatewayManagerStorage::create(miscStorage);
        if (!appGWMStorage) {
            XLOGD_ERROR("Creation of AVSGatewayManagerStorage failed");
            return false;
        }
        auto appGWManager =
            avsGatewayManager::AVSGatewayManager::create(std::move(appGWMStorage), appCustDataManager, appConfig, delAuth);
        if (!appGWManager) {
            XLOGD_ERROR("Creation of AVSGatewayManager failed");
            return false;
        }
        auto appSyncFactory = synchronizeStateSender::SynchronizeStateSenderFactory::create(appCtxtManager);
        if (!appSyncFactory) {
            XLOGD_ERROR("Creation of SynchronizeStateSenderFactory failed");
            return false;
        }


        std::vector<std::shared_ptr<avsCommon::sdkInterfaces::PostConnectOperationProviderInterface>> providers;
        providers.push_back(appSyncFactory);
        providers.push_back(appGWManager);
        providers.push_back(m_capabilitiesDelegate);

        auto postConnectSequencerFactory = acl::PostConnectSequencerFactory::create(providers);

        auto appHttpTransport = std::make_shared<acl::HTTP2TransportFactory>(
                std::make_shared<avsCommon::utils::libcurlUtils::LibcurlHTTP2ConnectionFactory>(),
                postConnectSequencerFactory,
                nullptr,
                nullptr);

        std::shared_ptr<alexaClientSDK::avsCommon::utils::AudioFormat> compatibleAudioFormat =
            alexaClientSDK::acsdkAudioInputStream::CompatibleAudioFormat::getCompatibleAudioFormat();

        compatibleAudioFormat->dataSigned = false;

        std::shared_ptr<alexaClientSDK::avsCommon::avs::AudioInputStream> sharedDataStream =
            alexaClientSDK::acsdkAudioInputStream::AudioInputStreamFactory::createAudioInputStream(compatibleAudioFormat, WORD_SIZE, MAX_READERS, AMOUNT_OF_AUDIO_DATA_IN_BUFFER);
        if (!sharedDataStream) {
            XLOGD_ERROR("Failed to create shared data stream!");
            return false;
        }

        auto aplRuntimeInterface = APLRuntimeInterfaceImpl::create(m_aplClientBridge);
        if (!aplRuntimeInterface) {
            XLOGD_ERROR("Failed to create APLRuntimeInterface!");
            return false;
        }

        auto aplRuntimePresentationAdapter =
            APLRuntimePresentationAdapter::create(aplRuntimeInterface, m_activityEventNotifier);

        if (!aplRuntimePresentationAdapter) {
            XLOGD_ERROR("Failed to create APLRuntimePresentationAdapter!");
            return false;
        }

        auto templateRuntimePresentationAdapter = sampleApplications::common::TemplateRuntimePresentationAdapter::create();

        if (!templateRuntimePresentationAdapter) {
            XLOGD_ERROR("Failed to create TemplateRuntimePresentationAdapter!");
            return false;
        }

        auto templateRuntimePresentationAdapterBridge =
            gui::TemplateRuntimePresentationAdapterBridge::create(templateRuntimePresentationAdapter);

        if (!templateRuntimePresentationAdapterBridge) {
            XLOGD_ERROR("Failed to create TemplateRuntimePresentationAdapterBridge!");
            return false;
        }

        m_templateRuntimeIPCHandler =
            ipc::TemplateRuntimeHandler::create(m_guiClient->getIPCRouter(), templateRuntimePresentationAdapterBridge);

        templateRuntimePresentationAdapter->addTemplateRuntimePresentationAdapterObserver(m_templateRuntimeIPCHandler);
        templateRuntimePresentationAdapter->addTemplateRuntimePresentationAdapterObserver(m_aplClientBridge);

        /*
         * Creating each of the audio providers. An audio provider is a simple package of data consisting of the stream
         * of audio data, as well as metadata about the stream. For each of the three audio providers created here, the same
         * stream is used since this sample application will only have one microphone.
         */

        // Creating tap to talk audio provider
        alexaClientSDK::capabilityAgents::aip::AudioProvider tapToTalkAudioProvider =
            alexaClientSDK::capabilityAgents::aip::AudioProvider::AudioProvider::TapAudioProvider(
                    sharedDataStream, *compatibleAudioFormat);

        // Creating hold to talk audio provider
        alexaClientSDK::capabilityAgents::aip::AudioProvider holdToTalkAudioProvider =
            alexaClientSDK::capabilityAgents::aip::AudioProvider::AudioProvider::HoldAudioProvider(
                    sharedDataStream, *compatibleAudioFormat);

        auto appMetrics = avsAppFactory->get<std::shared_ptr<avsCommon::utils::metrics::MetricRecorderInterface>>();

        auto cryptoFactory = avsAppFactory->get<std::shared_ptr<cryptoInterfaces::CryptoFactoryInterface>>();
        // Audio input
        std::shared_ptr<applicationUtilities::resources::audio::MicrophoneInterface> aspInput = nullptr;

        aspInputInteractionHandler = InteractionHandler<alexaClientSDK::sampleApplications::ipcServerSampleApp::gui::GUIManager>::Create();
        if (!aspInputInteractionHandler) {
            XLOGD_ERROR("Failed to create aspInputInteractionHandler");
            return false;
        }
        m_thunderVoiceHandler = ThunderVoiceHandler<alexaClientSDK::sampleApplications::ipcServerSampleApp::gui::GUIManager>::create(sharedDataStream, *compatibleAudioFormat);
        aspInput = m_thunderVoiceHandler;
        aspInput->startStreamingMicrophoneData();

        v_writer = m_thunderVoiceHandler->GetWriteHandler();

        if (!aspInput) {
            XLOGD_ERROR("Failed to create aspInput");
            return false;
        }

        alexaClientSDK::capabilityAgents::aip::AudioProvider
            appWakeAudioProv(capabilityAgents::aip::AudioProvider::null());

        /*
         * Creating the various feature clients which will add all the features that are used by the application.
         * The FeatureClientBuilder will glue them all together and build a single client which can access them
         */
        alexaClientSDK::sdkClient::SDKClientBuilder sdkClientBuilder;

        /*
         * Creating the DefaultClient builder - this client builds most of the core functionality required by the
         * application
         */

        auto defaultClientBuilder = defaultClient::DefaultClientBuilder::create(
                appDevInfo,
                appCustDataManager,
                m_externalMusicProviderMediaPlayersMap,
                m_externalMusicProviderSpeakersMap,
                m_adapterToCreateFuncMap,
                m_speakMediaPlayer,
                std::move(appAudioPlayerFactory),
                m_alertsMediaPlayer,
                m_notificationsMediaPlayer,
                m_bluetoothMediaPlayer,
                m_ringtoneMediaPlayer,
                m_systemSoundMediaPlayer,
                speakerInterface->speaker,
                audioDevices,
                alertInterface->speaker,
                notificationInterface->speaker,
                btInterface->speaker,
                rtInterface->speaker,
                appSystemAudioInterface->speaker,
                {},
                nullptr,
                appAudioFactory,
                delAuth,
                std::move(alertStorage),
                std::move(appMsgStorage),
                std::move(appNotifStorage),
                std::move(appDevSettingStorage),
                nullptr,
                miscStorage,
                {appUI},
                {appUI},
                std::move(appICMonitor),
                true,
                m_capabilitiesDelegate,
                appCtxtManager,
                appHttpTransport,
                appGWManager,
                appLocaleManager,
                {},
                /* systemTimezone*/ nullptr,
                firmwareVersion,
                true,
                nullptr,
                nullptr,
                appMetrics,
                nullptr,
                nullptr,
                std::make_shared<ExternalCapabilitiesBuilder>(appDevInfo),
                speakerManager::createChannelVolumeFactory(),
                true,
                std::make_shared<alexaClientSDK::acl::MessageRouterFactory>(),
                nullptr,
                capabilityAgents::aip::AudioProvider::null(),
                cryptoFactory); //nullptr for cryptofactory
        if (!defaultClientBuilder) {
            XLOGD_ERROR("Failed to create default client builder!");
            return false;
        }

        sdkClientBuilder.withFeature(std::move(defaultClientBuilder));

        /**
         * Creating the VisualCharacteristicsFeatureClientBuilder, this will add visual characteristics features to the
         * application
         */
        auto visualCharacteristicsFeatureBuilder = featureClient::VisualCharacteristicsFeatureClientBuilder::create();
        if (!visualCharacteristicsFeatureBuilder) {
            XLOGD_ERROR("Failed to create visual characteristics client builder!");
            return false;
        }
        sdkClientBuilder.withFeature(std::move(visualCharacteristicsFeatureBuilder));

        /**
         * Creating the VisualStateTrackerFeatureClientBuilder, this will add visual state tracking features to the
         * application
         */
        auto visualStateTrackerFeatureBuilder = featureClient::VisualStateTrackerFeatureClientBuilder::create();
        if (!visualStateTrackerFeatureBuilder) {
            XLOGD_ERROR("Failed to create visual state tracker client builder!");
            return false;
        }
        sdkClientBuilder.withFeature(std::move(visualStateTrackerFeatureBuilder));

        /**
         * Creating the PresentationOrchestratorFeatureClientBuilder, this will add presentation orchestrator features to
         * the application
         */
        auto presentationOrchestratorFeatureBuilder = featureClient::PresentationOrchestratorFeatureClientBuilder::create();
        if (!presentationOrchestratorFeatureBuilder) {
            XLOGD_ERROR("Failed to create presentation orchestrator client builder!");
            return false;
        }
        sdkClientBuilder.withFeature(std::move(presentationOrchestratorFeatureBuilder));

        /**
         * Creating the AlexaPresentationFeatureClientBuilder, this will add APL features to the application
         */
        auto alexaPresentationFeatureBuilder =
            featureClient::AlexaPresentationFeatureClientBuilder::create(APLVersion, aplRuntimePresentationAdapter);
        if (!alexaPresentationFeatureBuilder) {
            XLOGD_ERROR("Failed to create alexa presentation client builder!");
            return false;
        }
        sdkClientBuilder.withFeature(std::move(alexaPresentationFeatureBuilder));

        m_clientRegistry = sdkClientBuilder.build();
        if (!m_clientRegistry) {
            XLOGD_ERROR("Failed to build SDK Client!");
            return false;
        }

        m_defaultClient = m_clientRegistry->get<defaultClient::DefaultClient>();
        if (!m_defaultClient) {
            XLOGD_ERROR("Failed to retrieve default SDK client!");
            return false;
        }

        auto poFeatureClient = m_clientRegistry->get<featureClient::PresentationOrchestratorFeatureClient>();
        if (!poFeatureClient) {
            XLOGD_ERROR("Failed to retrieve PresentationOrchestratorFeatureClient!");
            return false;
        }

        auto aplFeatureClient = m_clientRegistry->get<featureClient::AlexaPresentationFeatureClient>();
        if (!aplFeatureClient) {
            XLOGD_ERROR("Failed to retrieve AlexaPresentationFeatureClient!");
            return false;
        }

        std::shared_ptr<alexaClientSDK::sampleApplications::common::EndpointAlexaLauncherHandler> launcherHandler;
#ifdef ENABLE_VIDEO_CONTROLLERS
        //m_executor = std::make_shared<alexaClientSDK::avsCommon::utils::threading::Executor>();

        auto visualStateTrackerFeatureClient = m_clientRegistry->get<featureClient::VisualStateTrackerFeatureClient>();
        if (!visualStateTrackerFeatureClient) {
            XLOGD_ERROR("setClientFailed, null state tracker client");
            return false;
        }

        // Create the endpoint focus adapter.
        auto endpointFocusAdapter = alexaClientSDK::sampleApplications::common::EndpointFocusAdapter::create(
                m_defaultClient->getAudioFocusManager(),
                poFeatureClient->getPresentationOrchestrator(),
                visualStateTrackerFeatureClient->getPresentationOrchestratorStateTracker());

        if (!endpointFocusAdapter) {
            XLOGD_ERROR("Failed to create EndpointFocusAdapter!");
            return false;
        }

        auto videoEndpointBuilder = m_defaultClient->createEndpointBuilder();
        if (!videoEndpointBuilder) {
            XLOGD_ERROR("Failed to create Video endpoint Builder!");
            return false;
        }

        videoEndpointBuilder->withDerivedEndpointId(VIDEO_ENDPOINT_DERIVED_ENDPOINT_ID)
            .withDeviceRegistration()
            .withDescription(VIDEO_ENDPOINT_DESCRIPTION)
            .withFriendlyName(VIDEO_ENDPOINT_FRIENDLY_NAME)
            .withManufacturerName(VIDEO_ENDPOINT_MANUFACTURER_NAME)
            .withAdditionalAttributes(
                    VIDEO_ENDPOINT_MANUFACTURER_NAME,
                    VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_MODEL,
                    VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_SERIAL_NUMBER,
                    VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_FIRMWARE_VERSION,
                    VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_SOFTWARE_VERSION,
                    VIDEO_ENDPOINT_ADDITIONAL_ATTRIBUTE_CUSTOM_IDENTIFIER)
            .withDisplayCategory(VIDEO_ENDPOINT_DISPLAYCATEGORY);

        auto videoEndpointCapabilitiesBuilder =
            std::make_shared<alexaClientSDK::sampleApplications::common::EndpointCapabilitiesBuilder>(endpointFocusAdapter);
        if (!videoEndpointCapabilitiesBuilder) {
            XLOGD_ERROR("addCapabilitiesBuilderToVideoEndpointFailed, invalidVideoEndpointCapabilitiesBuilder");
            return false;
        }
        videoEndpointBuilder->withEndpointCapabilitiesBuilder(videoEndpointCapabilitiesBuilder);

#ifdef INPUT_CONTROLLER
        // Enable the InputController on the Video Endpoint.
        auto inputControllerEndpointCapabilitiesBuilder =
            std::make_shared<alexaClientSDK::sampleApplications::common::InputControllerEndpointCapabilitiesBuilder>();
        if (!inputControllerEndpointCapabilitiesBuilder) {
            XLOGD_ERROR("addCapabilitiesBuilderToVideoEndpointFailed, invalidInputControllerEndpointCapabilitiesBuilder");
            return false;
        }
        videoEndpointBuilder->withEndpointCapabilitiesBuilder(inputControllerEndpointCapabilitiesBuilder);
#endif  // INPUT_CONTROLLER

        auto videoEndpoint = videoEndpointBuilder->build();
        if (!videoEndpoint) {
            XLOGD_ERROR("Failed to create Video Endpoint!");
            return false;
        }

        launcherHandler = videoEndpointCapabilitiesBuilder->getAlexaLauncherHandler();
        m_defaultClient->registerEndpoint(std::move(videoEndpoint));
#endif  // ENABLE_VIDEO_CONTROLLERS

#if defined(INPUT_CONTROLLER) && !defined(ENABLE_VIDEO_CONTROLLERS)
        // Enable the InputController on the default endpoint
        auto defaultEndpointInputControllerBuilder =
            std::make_shared<alexaClientSDK::sampleApplications::common::InputControllerEndpointCapabilitiesBuilder>();
        if (!defaultEndpointInputControllerBuilder) {
            XLOGD_ERROR("addCapabilitiesBuilderToDefaultEndpointFailed, invalidInputControllerEndpointCapabilitiesBuilder");
            return false;
        }

        m_defaultClient->getDefaultEndpointBuilder()->withEndpointCapabilitiesBuilder(
                defaultEndpointInputControllerBuilder);
#endif

        m_interactionManager = std::make_shared<alexaClientSDK::sampleApplications::common::InteractionManager>(
                m_defaultClient,
                aspInput,
                appUI,
                holdToTalkAudioProvider,
                tapToTalkAudioProvider,
                capabilityAgents::aip::AudioProvider::null(),
                nullptr,
                nullptr);

        if (m_interactionManager) {
            m_shutdownRequiredList.push_back(m_interactionManager);
        }

        m_guiManager = alexaClientSDK::sampleApplications::ipcServerSampleApp::gui::GUIManager::create(
                m_guiClient,
                m_activityEventNotifier,
                aspInput,
                m_interactionManager,
                launcherHandler);

        if (aspInputInteractionHandler) {
            // register interactions
            if (!aspInputInteractionHandler->Initialize(m_guiManager)) {
                XLOGD_ERROR("Failed to initialize aspInputInteractionHandle");
                return false;
            }
        }

        aplRuntimeInterface->setPresentationOrchestrator(poFeatureClient->getPresentationOrchestratorClient());
        templateRuntimePresentationAdapter->setPresentationOrchestrator(
                poFeatureClient->getPresentationOrchestratorClient());
        aplRuntimePresentationAdapter->setAlexaPresentationCA(aplFeatureClient->getAlexaPresentationCapabilityAgent());

        m_defaultClient->addSpeakerManagerObserver(appUI);
        m_defaultClient->addNotificationsObserver(appUI);
        m_defaultClient->addTemplateRuntimeObserver(templateRuntimePresentationAdapter);
        aplFeatureClient->addAPLCapabilityAgentObserver(aplRuntimePresentationAdapter);

        //m_defaultClient->addAlexaPresentationObserver(m_guiManager);

        m_defaultClient->addAlexaDialogStateObserver(m_guiManager);
        m_defaultClient->addAlexaDialogStateObserver(m_interactionManager);
        m_defaultClient->addAlexaDialogStateObserver(poFeatureClient->getVisualTimeoutManager());
        m_defaultClient->addAlexaDialogStateObserver(aplRuntimePresentationAdapter);

        m_defaultClient->addAudioPlayerObserver(m_guiManager);
        m_defaultClient->addAudioPlayerObserver(m_aplClientBridge);
        m_defaultClient->addAudioPlayerObserver(templateRuntimePresentationAdapter);
        m_defaultClient->addExternalMediaPlayerObserver(m_aplClientBridge);

        m_defaultClient->addCallStateObserver(m_interactionManager);
        m_defaultClient->getAudioFocusManager()->addObserver(m_guiManager);
        m_defaultClient->addAudioInputProcessorObserver(m_guiManager);

        m_activityEventNotifier->addObserver(poFeatureClient->getVisualTimeoutManager());
        m_activityEventNotifier->addObserver(aplRuntimePresentationAdapter);

        m_guiClient->setAPLRuntimePresentationAdapter(aplRuntimePresentationAdapter);

        m_guiManager->setClient(m_clientRegistry);
        m_guiClient->setGUIManager(m_guiManager);

        m_shutdownManager = m_defaultClient->getShutdownManager();
        if (!m_shutdownManager) {
            XLOGD_ERROR("Failed to get ShutdownManager!");
            return false;
        }

        // Thunder Input Manager
        m_thunderInputManager = ThunderInputManager::create(m_guiManager);
        if (!m_thunderInputManager) {
            XLOGD_ERROR("Failed to create m_thunderInputManager");
            return false;
        }

        /*
#ifdef ENABLE_REVOKE_AUTH
        // Creating the revoke authorization observer.
        auto revokeObserver = std::make_shared<RevokeAuthorizationObserver>(
        m_defaultClient->getRegistrationManager());
        m_defaultClient->addRevokeAuthorizationObserver(revokeObserver);
#endif  // ENABLE_REVOKE_AUTH
         */

        delAuth->addAuthObserver(m_guiClient);
        m_defaultClient->addRegistrationObserver(m_guiClient);
        m_capabilitiesDelegate->addCapabilitiesObserver(m_guiClient);

        m_authManager->setRegistrationManager(m_defaultClient->getRegistrationManager());

        auto httpPost = avsCommon::utils::libcurlUtils::HttpPost::createHttpPostInterface();
        auto keyStore = avsAppFactory->get<std::shared_ptr<cryptoInterfaces::KeyStoreInterface>>();

        m_lwaAdapter = acsdkAuthorization::lwa::LWAAuthorizationAdapter::create(
                configEntry,
                std::move(httpPost),
                appDevInfo,
                acsdkAuthorization::lwa::LWAAuthorizationStorage::createLWAAuthorizationStorageInterface(
                    configEntry, "", cryptoFactory, keyStore));

        if (!m_lwaAdapter) {
            XLOGD_ERROR("Failed to create LWA Adapter!");
            return false;
        }

        m_authManager->add(m_lwaAdapter);

        m_lwaAdapter->authorizeUsingCBL(cblAuthRequester);

        //m_guiManager->setDoNotDisturbSettingObserver(m_guiClient);
        m_guiManager->configureSettingsNotifications();

#ifdef ENABLE_CAPTIONS
        std::vector<std::shared_ptr<MediaPlayerInterface>> captionableMediaSources = m_audioMediaPlayerPool;
        captionableMediaSources.emplace_back(m_speakMediaPlayer);
        m_defaultClient->addCaptionPresenter(captionPresenter);
#endif

        m_guiManager->setIpcVersionManager(ipcVersionManager);
        m_guiManager->configureSettingsNotifications();

        m_guiManager->setAPLRuntimePresentationAdapter(aplRuntimePresentationAdapter);
        m_guiManager->setTemplateRuntimePresentationAdapterBridge(templateRuntimePresentationAdapterBridge);

        if (!m_guiClient->start()) {
            return false;
        }


        delAuth->addAuthObserver(m_thunderInputManager);
        m_defaultClient->addRegistrationObserver(m_thunderInputManager);
        m_defaultClient->addMessageObserver(m_thunderInputManager);
        m_defaultClient->addAlexaDialogStateObserver(m_thunderInputManager);
        m_defaultClient->addAudioPlayerObserver(m_thunderInputManager);

        // skillmapper
        // since smartscreen sdk is just initialized pass audioPlayer state as false(not playing).
        vta.handleSDKStateChangeNotification(skillmapper::VoiceSDKState::VTA_INIT, true, false);
        m_defaultClient->connect();
        return true;
    }


    bool SmartScreen::InitSDKLogs(const string& logLevel)
    {
        bool status = true;
        std::shared_ptr<avsCommon::utils::logger::Logger> thunderLogger = avsCommon::utils::logger::getThunderLogger();
        avsCommon::utils::logger::Level logLevelValue = avsCommon::utils::logger::Level::UNKNOWN;
        string logLevelUpper(logLevel);

        std::transform(logLevelUpper.begin(), logLevelUpper.end(), logLevelUpper.begin(), [](unsigned char c) { return std::toupper(c); });
        if (logLevelUpper.empty() == false) {
            logLevelValue = avsCommon::utils::logger::convertNameToLevel(logLevelUpper);
            if (avsCommon::utils::logger::Level::UNKNOWN == logLevelValue) {
                XLOGD_ERROR("Unknown log level");
                status = false;
            }
        } else {
            status = false;
        }

        if (status == true) {
            XLOGD_DEBUG("Running app with log level: %s", avsCommon::utils::logger::convertLevelToName(logLevelValue).c_str());
            thunderLogger->setLevel(logLevelValue);
            avsCommon::utils::logger::LoggerSinkManager::instance().initialize(thunderLogger);
        }
#if 0
        if (status == true) {
            apl::LoggerFactory::instance().initialize(std::make_shared<alexaClientSDK::sampleApplications::ipcServerSampleApp::AplCoreEngineSDKLogBridge>(alexaClientSDK::sampleApplications::ipcServerSampleApp::AplCoreEngineSDKLogBridge()));
        }

        return status;
#endif
        return true;
    }

    bool SmartScreen::JsonConfigToStream(std::vector<std::shared_ptr<std::istream>>& streams, const std::string& configFile)
    {
        if (configFile.empty()) {
            XLOGD_ERROR("Config filename is empty!");
            return false;
        }

        auto configStream = std::shared_ptr<std::ifstream>(new std::ifstream(configFile));
        if (!configStream->good()) {
            XLOGD_ERROR("Failed to read config file %s", configFile.c_str());
            return false;
        }

        streams.push_back(configStream);
        return true;
    }

    bool SmartScreen::Deinitialize()
    {
        XLOGD_DEBUG("Deinitialize()");
        return true;
    }

    // Audio Transmission
    void SmartScreen::Start()
    {
        XLOGD_DEBUG("AVS start voice...");

        if (m_isStarted == true) {
            XLOGD_DEBUG("The audiotransmission is already started. Skipping...");
        } else {
            m_isStarted = true;

            if (m_interactionManager) {
                m_interactionManager->holdToggled();
            } else {
                XLOGD_ERROR("m_interactionManager is NULL!");
            }
        }
    }

    void SmartScreen::Stop()
    {
        XLOGD_DEBUG("AVS stop voice...");

        if (m_isStarted == true) {
            if (m_interactionManager) {
                m_interactionManager->holdToggled();
            } else {
                XLOGD_ERROR("m_interactionManager is NULL!");
            }

            m_isStarted = false;
        }
    }

    void SmartScreen::Data(const uint32_t sequenceNo, const uint8_t data[], const uint16_t length)
    {
        XLOGD_DEBUG("AVS voice data...");

        if (v_writer) {
            size_t nWords = length / v_writer->getWordSize();
            ssize_t rc = v_writer->write(data, nWords);
            if (rc <= 0) {
                XLOGD_ERROR("Failed to write to stream with rc = %d", rc);
            }
        } else {
            XLOGD_ERROR("v_writer is null");
        }
    }
}

