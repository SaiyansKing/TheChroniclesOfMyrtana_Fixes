#include "hook.h"

#define STB_VORBIS_NO_CRT 1
#define STB_VORBIS_NO_STDIO 1
#define STB_VORBIS_NO_PUSHDATA_API 1
#define STB_VORBIS_NO_COMMENTS 1
#include "stb_vorbis.h"

struct AILSOUNDINFO
{
    int format;
    const void* data_ptr;
    unsigned int data_len;
    unsigned int rate;
    int bits;
    int channels;
    unsigned int samples;
    unsigned int block_size;
    const void* initial_ptr;
};

int __fastcall WAV_Read_File_G2(DWORD filePtr, int _EDX, DWORD _waveData, DWORD bytes)
{
    unsigned char* data = *reinterpret_cast<unsigned char**>(_waveData + 0x04);
    int result = reinterpret_cast<int(__thiscall*)(DWORD, void*, DWORD)>(*reinterpret_cast<DWORD*>(*reinterpret_cast<DWORD*>(filePtr) + 0xCC))(filePtr, data, bytes);
    if(bytes > 4 && !memcmp(data, "OggS", 4))
    {
        int error;
        stb_vorbis* vf = stb_vorbis_open_memory(data, static_cast<int>(bytes), &error, nullptr);
        if(!vf)
            return 0;

        stb_vorbis_info vi = stb_vorbis_get_info(vf);
        if(vi.sample_rate == 0)
            return 0;

        unsigned int full_length = stb_vorbis_stream_length_in_samples(vf);
        if(full_length == 0)
            return 0;

        unsigned int data_size = full_length * vi.channels * sizeof(short);
        unsigned int samplerate = vi.sample_rate;
        short bits_per_sample = 16;
        short channels = static_cast<short>(vi.channels);

        unsigned char* waveData = reinterpret_cast<unsigned char* (__cdecl*)(unsigned int)>(0x565F70)(data_size + 44);
        waveData[0] = 'R';
        waveData[1] = 'I';
        waveData[2] = 'F';
        waveData[3] = 'F';
        *reinterpret_cast<unsigned int*>(&waveData[4]) = data_size + 44 - 8;
        waveData[8] = 'W';
        waveData[9] = 'A';
        waveData[10] = 'V';
        waveData[11] = 'E';
        waveData[12] = 'f';
        waveData[13] = 'm';
        waveData[14] = 't';
        waveData[15] = ' ';
        waveData[16] = 0x10;
        waveData[17] = 0x00;
        waveData[18] = 0x00;
        waveData[19] = 0x00;
        waveData[20] = 0x01;
        waveData[21] = 0x00;
        *reinterpret_cast<unsigned short*>(&waveData[22]) = channels;
        *reinterpret_cast<unsigned int*>(&waveData[24]) = samplerate;
        *reinterpret_cast<unsigned int*>(&waveData[28]) = channels * samplerate * bits_per_sample / 8;
        *reinterpret_cast<unsigned short*>(&waveData[32]) = channels * bits_per_sample / 8;
        *reinterpret_cast<unsigned short*>(&waveData[34]) = bits_per_sample;
        waveData[36] = 'd';
        waveData[37] = 'a';
        waveData[38] = 't';
        waveData[39] = 'a';
        *reinterpret_cast<unsigned int*>(&waveData[40]) = data_size;
        stb_vorbis_seek(vf, 0);
        stb_vorbis_get_samples_short_interleaved(vf, vi.channels, reinterpret_cast<short*>(waveData + 44), full_length * vi.channels);
        stb_vorbis_close(vf);

        *reinterpret_cast<unsigned int*>(_waveData + 0x00) = data_size + 44; // Change wave size
        reinterpret_cast<void(__cdecl*)(void*)>(0x565F80)(data); // Delete old memory
        *reinterpret_cast<unsigned char**>(_waveData + 0x04) = waveData; // Assign new memory
    }
    return result;
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID)
{
    if(reason == DLL_PROCESS_ATTACH)
    {
        DWORD baseAddr = reinterpret_cast<DWORD>(GetModuleHandleA(nullptr));
        if(*reinterpret_cast<DWORD*>(baseAddr + 0x168) == 0x3D4318 && *reinterpret_cast<DWORD*>(baseAddr + 0x3D43A0) == 0x82E108 && *reinterpret_cast<DWORD*>(baseAddr + 0x3D43CB) == 0x82E10C)
        {
            if(HMODULE vdfs32g = GetModuleHandleA("Vdfs32g.dll"))
                OverWriteByte(reinterpret_cast<DWORD>(vdfs32g) + 0x19BE7, 0x44);

            OverWriteByte(0x4FBB4F, 0x56);
            HookCallN(0x4FBB52, reinterpret_cast<DWORD>(&WAV_Read_File_G2));
        }
    }
    return TRUE;
}
