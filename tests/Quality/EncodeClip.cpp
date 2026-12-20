// Opt-in GPU regression tool. Compile instead of MultiverseCore.obj and link
// Core10SharedFrameRing.obj + Core10WgcCapture.obj from a Release x64 build.
// Input: tightly packed BGRA. No screen capture or network connection.
#include "../../src/Leveling/Multiverse.Core/MultiverseCore.cpp"
#include <fstream>
#include <iostream>
#include <iomanip>
int main(int argc, char** argv)
{
    if (argc != 8 && argc != 9) return 2;
    const bool hevc = argc == 9 && std::string(argv[8]) == "hevc";
    if (argc == 9 && !hevc) return 2;
    std::ifstream input(argv[1],std::ios::binary);
    std::ofstream output(argv[2],std::ios::binary);
    const uint32_t w = std::stoul(argv[3]), h = std::stoul(argv[4]);
    const uint32_t preset = std::stoul(argv[5]), kbps = std::stoul(argv[6]), frames = std::stoul(argv[7]);
    if (!input || !output || !w || !h || w>4096 || h>4096 || frames<1) return 3;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context))) return 4;
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=w; desc.Height=h; desc.MipLevels=desc.ArraySize=desc.SampleDesc.Count=1;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM; desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    ComPtr<ID3D11Texture2D> texture;
    if (FAILED(device->CreateTexture2D(&desc,nullptr,&texture))) return 5;
    AsyncNvencD3D11 encoder;
    auto status=encoder.Start(device.Get(),w,h,w,h,60,kbps,preset,true,LAB_MODE_EXTERNAL_ARGB,nullptr,hevc);
    if (status != NV_ENC_SUCCESS) { std::wcerr<<encoder.LastStage()<<L" "<<status; return 6; }
    encoder.SetPacketConsumerActive(true);
    std::vector<uint8_t> pixels(w*h*4), bytes(8*1024*1024);
    std::vector<double> ms;
    uint32_t keys=0, maxBytes=0;
    for (uint32_t n=1;n<=frames;++n)
    {
        if (!input.read(reinterpret_cast<char*>(pixels.data()),pixels.size())) return 7;
        context->UpdateSubresource(texture.Get(),0,nullptr,pixels.data(),w*4,0);
        context->Flush();
        auto begin=std::chrono::steady_clock::now();
        bool taken=false;
        std::atomic<bool> released=false;
        status=encoder.SubmitExternalArgb(texture.Get(),n,n==1,[&]{released=true;},&taken);
        if (status!=NV_ENC_SUCCESS || !taken) { std::cerr<<"submit "<<n<<" "<<status; encoder.Stop(); return 8; }
        uint32_t size=0; uint64_t id=0; int32_t key=0;
        while (!released || encoder.PopPacket(bytes.data(),static_cast<uint32_t>(bytes.size()),&size,&id,&key)==S_FALSE)
        {
            if (std::chrono::steady_clock::now()-begin>std::chrono::seconds(3)) {encoder.Stop(); return 9;}
            std::this_thread::yield();
        }
        ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
        if (id!=n || !size || !output.write(reinterpret_cast<char*>(bytes.data()),size)) return 10;
        if (IsIdr(std::vector<uint8_t>(bytes.begin(), bytes.begin()+size), hevc) != (key!=0)) return 11;
        keys+=key; maxBytes=std::max(maxBytes,size);
    }
    std::sort(ms.begin(), ms.end());
    std::cout<<"preset="<<encoder.EffectivePreset()<<" frames="<<frames<<" keyframes="<<keys<<" maxBytes="<<maxBytes
             <<" median_ms="<<ms[frames/2]<<" p95_ms="<<ms[frames*95/100]<<std::endl;
    return 0;
}
