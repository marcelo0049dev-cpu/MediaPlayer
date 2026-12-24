# MediaPlayer

Leitor de vídeo e áudio em C++20 / Qt 6 (Windows e Linux), tema escuro violeta.

## Funcionalidades
- Ecrã inicial para escolher **Vídeo** ou **Áudio**.
- **Vídeo**: playlist animada, ecrã inteiro com controlos que se escondem, legendas externas `.srt`/`.vtt` (deslocamento G/H) e embutidas, faixas de áudio, formato da imagem, velocidade 0.25×–4×.
- **Áudio**: visualizador em círculo ondulado com a capa do álbum a girar e reacção ao nível do som (Qt ≥ 6.8), título/artista, playlist.
- Playlist: arrastar para reordenar, largar ficheiros/pastas, ordenar (natural/nome), guardar e abrir `.m3u/.m3u8`, URLs, menu de contexto.
- Retoma de onde ficou, memória da playlist, temporizador de sono, aleatório/repetir, modo mini, sempre visível.
- Instância única ("Abrir com…" reaproveita a janela), linha de comandos (`--video`, `--audio`, ficheiros).
- MPRIS2 (Linux): teclas multimédia e controlo pelo ambiente de trabalho.
- Preferências, atalhos (F1) e Sobre.

## Compilar
Requer Qt 6.4+ (Widgets, Multimedia, MultimediaWidgets, Network; DBus opcional no Linux), CMake 3.21+.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build        # testes unitários

## Distribuir
- **Windows**: `packaging/windows/build-windows.ps1` (windeployqt + instalador Inno Setup `installer.iss`).
- **Linux**: `packaging/linux/build-appimage.sh` (linuxdeploy). Também há `.desktop` e AppStream; `cpack` gera `.tar.gz`.
- **CI**: `.github/workflows/build.yml` compila, testa e empacota em tags `v*`.

## Atalhos principais
Espaço/K reproduzir · ←/→ saltar · ↑/↓ volume · M silenciar · N/P seguinte/anterior · S parar · R aleatório · T repetir · `[` `]` `\` velocidade · L playlist · F/F11 ecrã inteiro · C legendas · A faixa de áudio · Ctrl+O importar · Ctrl+U URL · Ctrl+M modo mini · Ctrl+T sempre visível · F1 lista completa.

## Limitações conhecidas
- Sem equalizador nem brilho/contraste (a API do Qt não os oferece).
- Sem traduções (.ts) nem pré-visualização do vídeo ao passar no slider.
- Windows: sem integração SMTC; Wayland ignora "sempre visível".
- Codecs: depende do backend multimédia do Qt (FFmpeg/GStreamer); ver `THIRD_PARTY_NOTICES.md`.
- Antes de publicar: rever `LICENSE` (placeholder MIT) e o id AppStream.
