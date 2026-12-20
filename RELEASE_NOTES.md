# Leveling 11.75.1-rc.15

Atualizem os dois PCs. Em **Transmissão**, escolha **H.265 automático** e clique em **Salvar perfil** para usar 1080p, 60 FPS, 20 Mbps e NVENC P4. O codec negociado aparece na mesma aba durante a sessão.

- Corrigimos a recuperação de imagem no cliente NVIDIA. Quando a fila de vídeo atrasava, o decoder podia descartar o primeiro quadro-chave de recuperação e mostrar blocos até o seguinte. O ajuste vale para H.265 e H.264.
- H.265 por hardware até 60 FPS com NVENC no host e NVDEC compatível no cliente. A opção **Preferir H.265** começa ligada. Os valores de resolução, FPS e bitrate já salvos são mantidos.
- O vídeo usa HEVC Main de 8 bits, sem quadros B nem espera por quadros futuros. A qualidade e a latência dependem da cena, das GPUs e da rede.
- Clientes antigos, o decoder do Windows e perfis acima de 60 FPS continuam em H.264. Se a inicialização do H.265 falhar ou o cliente receber quadros completos sem conseguir decodificar nenhum, o host tenta H.264 na mesma conexão.
- Para forçar H.264, desative **Preferir H.265** e salve antes de conectar.
