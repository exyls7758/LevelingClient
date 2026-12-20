# Leveling 11.75.1-rc.13

Em Transmissão, escolha **Alta fidelidade** e salve para usar 1080p a 60 FPS, 20 Mbps e NVENC P5. Se precisar de mais folga na GPU, use P4. O Leveling preserva o perfil salvo ao atualizar.

- P5, P6 e P7 agora chegam ao encoder. Até 60 FPS, o P4 usa uma primeira passagem reduzida e P5 a P7 analisam o quadro em resolução completa. Mantivemos H.264 sem quadros B.
- Ajustamos as cores BT.709 e a reprodução de tons neutros no cliente NVIDIA.
- Em Controle, **Ativar P2 sem vídeo** fixa o segundo slot só nesta sessão. O Leveling centraliza a reserva de P1, verifica a resposta no Windows e avisa o cliente sobre confirmação, conflito ou falta de permissão.
- Atualizem os dois PCs. Com o controle desativado no Parsec, conectem no Leveling e ativem o P2 no host e **Detectar e enviar** no cliente antes de abrir o jogo. A atribuição final de jogadores depende do jogo.
