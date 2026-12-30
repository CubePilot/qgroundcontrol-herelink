#pragma once

#include <QObject>
#include <QTimer>

#include "MAVLinkProtocol.h"
#include "VideoSettings.h"
#include "SettingsManager.h"

Q_DECLARE_LOGGING_CATEGORY(VideoStreamControlLog)

class VideoStreamControl : public QObject
{
    Q_OBJECT
public:
    VideoStreamControl();
    ~VideoStreamControl();

    Q_PROPERTY(bool settingInProgress READ settingInProgress NOTIFY settingInProgressChanged)
    bool settingInProgress() { return _settingInProgress; }

    Q_PROPERTY(uint8_t currentHdmiInput READ currentHdmiInput NOTIFY currentHdmiInputChanged)
    uint8_t currentHdmiInput() { return _currentHdmiInput; }

    Q_PROPERTY(bool cameraInfoReceived READ cameraInfoReceived NOTIFY cameraInfoReceivedChanged)
    bool cameraInfoReceived() { return _cameraInfoReceived; }

    Q_PROPERTY(uint8_t currentResolution READ currentResolution NOTIFY currentResolutionChanged)
    uint8_t currentResolution() { return _currentResolution; }

    Q_PROPERTY(uint8_t currentActiveSource READ currentActiveSource NOTIFY currentActiveSourceChanged)
    uint8_t currentActiveSource() { return _currentActiveSource; }

signals:
    void settingInProgressChanged();
    void videoNeedsReset();
    void decodingNeedsRestart();  // Lighter-weight reset: just restart decoder/sink, keep RTSP alive
    void cameraSwitchRequested();   // The video from the air unit is about to switch to another camera
    void currentHdmiInputChanged();
    void cameraInfoReceivedChanged();
    void currentResolutionChanged();
    void currentActiveSourceChanged();

private slots:
    void _mavlinkMessageReceived(LinkInterface *link, mavlink_message_t message);
    void _cameraIdChanged();
    void _activeSourceChanged();
    void _resolutionChanged();
    void _requestVideoStreamInfo();
    void _switchTimeout();

private:
    int _systemId;
    LinkInterface *_linkInterface;
    MAVLinkProtocol *_mavlinkProtocol;
    VideoSettings *_videoSettings;
    QTimer _switchTimer;                // Retries until the air unit confirms the requested camera
    QTimer _resolutionSwitchTimer;      // Expires _resolutionSwitchPending
    int _switchRetries = 0;
    int _reportedCameraId = -1;         // Last camera reported by the air unit, -1 if unknown
    uint32_t _cameraServiceUid;
    uint32_t _cameraCount;
    uint32_t _cameraIdSetting;          // Camera we want the air unit to use
    bool _settingInProgress;
    bool _cameraInfoReceived;
    bool _resolutionSwitchPending;  // Suppress encoder resets during resolution change
    uint8_t _currentHdmiInput;
    uint8_t _currentResolution;
    uint8_t _currentActiveSource;  // 0=HDMI1, 1=HDMI2, 2=RTSP1, 3=RTSP2

    void _handleHeartbeatInfo(LinkInterface* link, mavlink_message_t& message);
    void _handleVideoStreamInformation(mavlink_message_t& message);
    void _switchCamera(uint32_t cameraId, bool lockUi);
    void _sendSwitchRequest();
    void _switchDone();
    void _followAirUnitCamera(uint32_t cameraId);
    void _startVideoStreaming();
    void _setSettingInProgress(bool inProgress);

    static constexpr int kSwitchRetryMs = 3000;
    static constexpr int kSwitchMaxRetries = 4;             // Gives up 15 s after the first request
    static constexpr int kResolutionSwitchTimeoutMs = 10000;
};
