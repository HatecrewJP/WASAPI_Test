#include "math.h"
#include "stdio.h"
#include "mmdeviceapi.h"
#include "audioclient.h"

#include "Functiondiscoverykeys_devpkey.h"
#include "audioclientactivationparams.h"


#define REFTIMES_PER_SEC  10000000
#define PI32 3.14159265359f

#define ArrayCount(x) sizeof(x)/sizeof(*(x))
#define str(s) #s





void LogWaveFormatValues(){
    int WaveFormatArray[] = {
        WAVE_FORMAT_PCM,
        WAVE_FORMAT_IEEE_FLOAT,
        WAVE_FORMAT_DRM,
        WAVE_FORMAT_EXTENSIBLE,
        WAVE_FORMAT_ALAW,
        WAVE_FORMAT_MULAW,
        WAVE_FORMAT_ADPCM,
        WAVE_FORMAT_MPEG,
        WAVE_FORMAT_DOLBY_AC3_SPDIF,
        WAVE_FORMAT_WMASPDIF
    };
    char *WaveFormatStringArray[] = {
        str(WAVE_FORMAT_PCM),
        str(WAVE_FORMAT_IEEE_FLOAT),
        str(WAVE_FORMAT_DRM),
        str(WAVE_FORMAT_EXTENSIBLE),
        str(WAVE_FORMAT_ALAW),
        str(WAVE_FORMAT_MULAW),
        str(WAVE_FORMAT_ADPCM),
        str(WAVE_FORMAT_MPEG),
        str(WAVE_FORMAT_DOLBY_AC3_SPDIF),
        str(WAVE_FORMAT_WMASPDIF)
    };
    for(int i = 0; i < ArrayCount(WaveFormatArray); i++){
        printf("%-30s: %#010x\n",WaveFormatStringArray[i],WaveFormatArray[i]);
    }
    printf("\n");
}


void Log(int log){
    printf("%d\n",log);
}
#define Assert(x) if(x == 0){__debugbreak();}


void LogState(DWORD State){
    switch(State){
        case DEVICE_STATE_ACTIVE:{
            printf("DEVICE_STATE_ACTIVE\n");
        }break;
        case DEVICE_STATE_DISABLED:{
            printf("DEVICE_STATE_DISABLED\n");
        }break;
        case DEVICE_STATE_NOTPRESENT:{
            printf("DEVICE_STATE_NOTPRESENT\n");
        }break;
        case DEVICE_STATE_UNPLUGGED:{
            printf("DEVICE_STATE_UNPLUGGED\n");
        }break;
        default:{
            printf("Unknown State\n");
        }
    }
}

void LogDefaultEndpointFriendlyName(IMMDeviceEnumerator *DeviceEnumerator,EDataFlow Flow,ERole Role){
    //printf("Device ");
    if(Flow == eRender){
        printf("Render-");
    }
    else{
        Assert(Flow==eCapture);
        printf("Capture, ");
    }
    
    switch(Role){
        case eConsole:{
            printf("Console");
        }break;
        case eMultimedia:{
            printf("Multimedia");
        }break;
        case eCommunications:{
            printf("Communications");
        }break;
        default:{
            printf("------");
        }
    }
    
    IMMDevice *DefaultDeviceRender = 0;
    DeviceEnumerator->GetDefaultAudioEndpoint(Flow,Role,&DefaultDeviceRender);
    IPropertyStore *DefaultProperty = 0;
    DefaultDeviceRender->OpenPropertyStore(STGM_READ,&DefaultProperty);
    PROPVARIANT Property = {};
    DefaultProperty->GetValue(PKEY_Device_FriendlyName,&Property);
    Assert(Property.vt == VT_LPWSTR);
    wprintf(L": %s\n",Property.pwszVal);
    printf("\n");
    
}

void LogAllDeviceDescs(IMMDeviceEnumerator *DeviceEnumerator){
    int hr = 0;
    IMMDeviceCollection *DeviceCollection;
    hr = DeviceEnumerator->EnumAudioEndpoints(eRender,DEVICE_STATEMASK_ALL,&DeviceCollection);
    
    unsigned DeviceCount = 0;
    hr = DeviceCollection->GetCount(&DeviceCount);
    
    
    for(int i = 0; i < DeviceCount; i++){
        
        IMMDevice *Device = 0;
        hr = DeviceCollection->Item(i,&Device);
        
        LPWSTR Id = 0;
        hr = Device->GetId(&Id);
        CoTaskMemFree(Id);
        
        DWORD State = 0;
        hr = Device->GetState(&State);
        LogState(State);
        IPropertyStore *Properties = 0;
        hr = Device->OpenPropertyStore(STGM_READ,&Properties);
        PROPVARIANT DeviceDesc = {};
        hr = Properties->GetValue(PKEY_Device_DeviceDesc,&DeviceDesc);
        Assert(DeviceDesc.vt == VT_LPWSTR);
        wprintf(L"%s\n",DeviceDesc.pwszVal);
        printf("\n");
    }
    
}
void LogAllDefaultEndpoints(IMMDeviceEnumerator *DeviceEnumerator){
    
    LogDefaultEndpointFriendlyName(DeviceEnumerator,eRender,eConsole);
    LogDefaultEndpointFriendlyName(DeviceEnumerator,eRender,eMultimedia);
    LogDefaultEndpointFriendlyName(DeviceEnumerator,eRender,eCommunications);
    
    LogDefaultEndpointFriendlyName(DeviceEnumerator,eCapture,eConsole);
    LogDefaultEndpointFriendlyName(DeviceEnumerator,eCapture,eMultimedia);
    LogDefaultEndpointFriendlyName(DeviceEnumerator,eCapture,eCommunications);
    
}

int main(){
    int hr = 0;
    hr = CoInitialize(NULL);
    
    CLSID CLSID_DevEnum = __uuidof(MMDeviceEnumerator);
    IID IID_IDevEnum = __uuidof(IMMDeviceEnumerator);
    
    IMMDeviceEnumerator *DeviceEnumerator = 0;
    hr = CoCreateInstance(CLSID_DevEnum,
                          NULL,
                          CLSCTX_ALL,
                          IID_IDevEnum,
                          (void**)&DeviceEnumerator);
    
    
    IMMDevice *CurrentAudioDevice = 0;
    DeviceEnumerator->GetDefaultAudioEndpoint(eRender,eConsole,&CurrentAudioDevice);
    
    IAudioClient *CurrentAudioClient = 0;
    IID IID_IAudioClient = __uuidof(IAudioClient);
    hr = CurrentAudioDevice->Activate(IID_IAudioClient,CLSCTX_ALL,NULL,(void**)&CurrentAudioClient);
    
    REFERENCE_TIME BufferDuration = 4 * REFTIMES_PER_SEC;
    
    WAVEFORMATEXTENSIBLE *WaveFormatEx = 0;
    CurrentAudioClient->GetMixFormat((WAVEFORMATEX**)&WaveFormatEx);
    WAVEFORMATEX *WaveFormat = &WaveFormatEx->Format;
    
    //Assert that Format is IEEE float
    Assert(IsEqualGUID(WaveFormatEx->SubFormat,KSDATAFORMAT_SUBTYPE_IEEE_FLOAT));
    
    long long DefaultDevicePeriod = BufferDuration;
    long long MinDevicePeriod;
    hr = CurrentAudioClient->GetDevicePeriod(&DefaultDevicePeriod,&MinDevicePeriod);
    
    Log(DefaultDevicePeriod); //audio engine processing interval in 100ns 
    Log(MinDevicePeriod); //min audio endpoint processing interval in 100ns
    
    hr =  CurrentAudioClient->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                         0,BufferDuration,
                                         0,WaveFormat,
                                         0);
    Assert(hr==S_OK);
    unsigned AudioBufferSize = 0;
    hr = CurrentAudioClient->GetBufferSize(&AudioBufferSize);
    
    unsigned PaddingFrameCount = 0;
    hr = CurrentAudioClient->GetCurrentPadding(&PaddingFrameCount);
    
    unsigned FreeAudioFramesCount = AudioBufferSize - PaddingFrameCount;
    unsigned FrameSize = WaveFormat->nBlockAlign;
    unsigned SecondsToWrite = 3;
    unsigned FramesToWrite = SecondsToWrite * WaveFormat->nSamplesPerSec;
    
    Log(AudioBufferSize);
    Log(PaddingFrameCount);
    Log(FreeAudioFramesCount);
    Log(FrameSize);
    
    long long StreamLatency;
    hr = CurrentAudioClient->GetStreamLatency(&StreamLatency);
    Log(StreamLatency);
    
    IAudioRenderClient *RenderClient = 0;
    hr = CurrentAudioClient->GetService(__uuidof(IAudioRenderClient),(void**)&RenderClient);
    float Volume = 1.0f;
    
    ISimpleAudioVolume *SimpleAudioVolume = 0;
    hr = CurrentAudioClient->GetService(__uuidof(ISimpleAudioVolume),(void**)&SimpleAudioVolume);
    for(int i = 0; i < 5; i++){
        float *AudioBufferData = 0;
        //Assert that the wave format is 32-bit float
        Assert(sizeof(*AudioBufferData)*8==WaveFormat->wBitsPerSample);
        
        hr = RenderClient->GetBuffer(FramesToWrite,(BYTE**)&AudioBufferData);
        
        float *Sample = AudioBufferData;
        float PitchHz = 61.0f;
        float WavePeriod = (float)WaveFormat->nSamplesPerSec / PitchHz;
        float tSine = 0;
        for(int i = 0; i < FramesToWrite; i++){
            float SineValue = sinf(tSine);
            float Value = SineValue;
            *Sample++=Value;
            *Sample++=Value;
            tSine += 2.0f * PI32 * 1.0f/WavePeriod;
        }
        hr = RenderClient->ReleaseBuffer(FramesToWrite,0);
        int SleepMS = BufferDuration / REFTIMES_PER_SEC *  1000;
        hr = CurrentAudioClient->Start();
        
        Volume-= 0.1f;
        SimpleAudioVolume->SetMasterVolume(Volume,0);
        Sleep(SleepMS);
    }
    
    
    
}