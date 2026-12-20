# Regressão local de qualidade

O teste usa o mesmo caminho de entrada BGRA e o mesmo encoder assíncrono do Leveling. Requer um build nativo x64 Release com NVENC, a GPU NVIDIA do host e o Developer PowerShell x64 do Visual Studio. Não inclui mídia nem publica resultados.

A partir da raiz do repositório, execute no PowerShell. As variáveis `$ff` e `$clip` devem indicar o executável local do FFmpeg e um vídeo de referência a 60 FPS. Ajuste as dimensões ao tamanho nativo do vídeo. O exemplo usa 4,84 GB temporários para 600 quadros.

```powershell
New-Item -ItemType Directory -Force evidence
$objs='src/Leveling/Multiverse.Core/obj/x64/Release'
cl.exe /nologo /std:c++20 /utf-8 /O2 /MT /EHsc /DMULTIVERSECORE_EXPORTS /DWIN32_LEAN_AND_MEAN /DNOMINMAX /DUNICODE /D_UNICODE /DNDEBUG /DMULTIVERSE_NVENC=1 /I"$env:NV_CODEC_SDK/Interface" tests/Quality/EncodeClip.cpp /Fo:evidence/EncodeClip.obj /Fe:evidence/EncodeClip.exe /link "$objs/Core10SharedFrameRing.obj" "$objs/Core10WgcCapture.obj" d3d11.lib dxgi.lib d3dcompiler.lib windowsapp.lib runtimeobject.lib advapi32.lib user32.lib /LTCG /IMPLIB:evidence/EncodeClip.lib
& $ff -ss 5 -i $clip -map 0:v -an -frames:v 600 -pix_fmt bgra -f rawvideo evidence/source.bgra
& ./evidence/EncodeClip.exe evidence/source.bgra evidence/p5.h264 1868 1080 5 15000 600
& ./evidence/EncodeClip.exe evidence/source.bgra evidence/p4.hevc 1868 1080 4 15000 600 hevc
& $ff -f rawvideo -pix_fmt bgra -video_size 1868x1080 -framerate 60 -i evidence/source.bgra -r 60 -i evidence/p5.h264 -lavfi "[0:v]format=gbrp,split[a][b];[1:v]scale=in_color_matrix=bt709:in_range=tv:out_range=pc,format=gbrp,split[c][d];[a][c]ssim=shortest=1:stats_file=evidence/p5.ssim[x];[b][d]psnr=shortest=1[y]" -map '[x]' -map '[y]' -an -f null -
```

Repita o comando de métricas trocando `p5.h264` por `p4.hevc` e `p5.ssim` por `p4.ssim`. Compare a saída de cada versão com a mesma entrada, conferindo o número de quadros, os bytes reais, SSIM e PSNR. O tempo mede submissão até pacote disponível em série. A leitura do arquivo fica fora desse tempo. O resultado depende da cena e da carga da GPU.

Para a apresentação real, use `Leveling.exe --video-self-test <arquivo> --seconds 30 --fps 60 --high-fidelity --exercise-presentation`. Esse teste captura o monitor e usa apenas a rede local de loopback. Troque `--high-fidelity` (H.264 P5) por `--hevc` (H.265 P4) para comparar. Acrescente `--exercise-codec-switch` para começar pelo outro codec e trocar antes de iniciar o envio. A opção `--synthetic` substitui a entrada de vídeo por uma textura de cor variável a uma cadência fixa. É útil para avaliar FPS sem depender de mudanças no desktop. Não mede qualidade em jogos ou latência de rede.

## Recuperação NVDEC

Com os dois vídeos de 600 quadros acima e `$probe` apontando para ffprobe, execute o teste abaixo. Ele remove os quadros de 60 a 120 para simular uma fila descartada até a próxima IDR, compara seis prévias BGRA com as da reprodução integral e exige 539 quadros decodificados. A comparação verifica a recuperação da mesma codificação, sem avaliar fidelidade em relação à fonte.

```powershell
cl.exe /nologo /std:c++20 /utf-8 /O2 /MT /EHsc tests/Quality/DecodeRecovery.cpp /Fo:evidence/DecodeRecovery.obj /Fe:evidence/DecodeRecovery.exe /link src/Leveling/Multiverse.Core/bin/x64/Release/Multiverse.Core.lib
if ($LASTEXITCODE) { throw 'Falha ao compilar' }
$env:PATH="$pwd/native;$env:PATH"
foreach ($name in 'p5.h264','p4.hevc') {
    $f="evidence/$name"
    & $probe -v error -select_streams v -show_entries packet=size,flags -of csv=p=0 $f | Set-Content -Encoding ascii "$f.frames"
    & ./evidence/DecodeRecovery.exe ($name.Split('.')[1]) $f "$f.frames"
    if ($LASTEXITCODE) { throw "Falha no teste de $name" }
}
```

## Controle

Para a regressão de P2, inicie duas instâncias com `--session-loopback-test <nova-pasta> --test-virtual-p2`, uma com `--host` e outra com `--client`. Use um PC de teste com ViGEmBus, entrada de controle habilitada e P1/P2 livres, sem jogos abertos. O cliente envia eixos simulados. O host confere as leituras do Windows e a liberação dos controles. A sessão de diagnóstico começa depois da etapa de autorização.
