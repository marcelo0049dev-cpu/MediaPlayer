# Avisos de terceiros

O MediaPlayer é construído com bibliotecas de terceiros. Ao distribuir o programa, inclua este ficheiro.

## Qt 6

- Módulos usados: Core, Gui, Widgets, Network, Multimedia, MultimediaWidgets e (no Linux) DBus.
- Licença: **GNU LGPL v3** (também disponível sob licença comercial da Qt Company).
- Obrigações ao distribuir com a licença LGPL:
  - ligar o Qt **dinamicamente** (é o que `windeployqt` e o AppImage fazem);
  - incluir o texto da LGPL v3 e dos avisos de copyright do Qt (https://www.qt.io/licensing/open-source-lgpl-obligations);
  - permitir que o utilizador substitua as bibliotecas Qt (não bloquear essa substituição no instalador);
  - indicar onde obter o código-fonte do Qt (https://download.qt.io/).

## FFmpeg (backend multimédia do Qt 6.5+)

- Distribuído dentro dos plugins de multimédia do Qt (`ffmpegmediaplugin`), licença **LGPL v2.1+** nas compilações oficiais do Qt.
- Aplicam-se as mesmas regras de ligação dinâmica e de aviso.
- Alguns codecs (H.264, H.265, AAC…) estão cobertos por patentes em certos países; confirme a situação antes de distribuir
  comercialmente. No Windows e no Linux o programa pode usar os codecs do próprio sistema, o que costuma evitar o problema.

## Ícones

Todos os ícones são desenhados em código (`views/Icons.cpp`) e fazem parte deste projecto.
