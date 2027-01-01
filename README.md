# TV no HDMI

Um botão ao lado do relógio do Windows que joga a imagem do PC para a TV e traz de volta. É um mod do [Windhawk](https://windhawk.net).

- **Ligado (verde)**: a imagem fica só na TV, pelo HDMI. Os outros monitores apagam.
- **Desligado (cinza)**: a imagem volta aos monitores, na posição em que estavam.
- **Ctrl+Alt+F12** faz o mesmo que o clique, mesmo sem ver a tela.

Se o PC reiniciar com a TV ligada, ele volta nos monitores. Se o carregador do notebook falhar por um instante, a imagem continua na TV. O mod roda dentro do Explorer e não abre nenhum processo. Não precisa de root nem de TV LG.

## Instalar com o Claude

Abra o Claude Code no computador e peça:

> Clone https://github.com/disnu/tv-no-hdmi e instale neste PC.

O Claude lê o [CLAUDE.md](CLAUDE.md), guia você pela janela do Windhawk e pergunta se quer também os projetos irmãos.

## Instalar sem o Claude

1. Instale o [Windhawk](https://windhawk.net).
2. Crie um mod novo, apague o exemplo, cole o conteúdo de [`tv-no-hdmi.wh.cpp`](tv-no-hdmi.wh.cpp), compile e saia do modo de edição.
3. Nos ajustes do mod, escreva o começo do nome da TV, como aparece em Configurações > Tela > Exibição avançada. O padrão é `LG TV`.

Se já usa uma versão antiga, desative-a antes: dois botões iguais brigam pelo mesmo atalho.

## Para outros programas

Qualquer programa pode pedir a troca. Ache a janela de título `TvNoHdmi` e mande a mensagem registrada `TvNoHdmi.Trocar`, com `wParam` 1 (só na TV) ou 0 (monitores):

```cpp
HWND b = FindWindowW(nullptr, L"TvNoHdmi");
if (b) PostMessageW(b, RegisterWindowMessageW(L"TvNoHdmi.Trocar"), 1, 0);
```

## Projetos irmãos

| Projeto | O que faz | Precisa deste? |
|---|---|---|
| [controle-tv-lg](https://github.com/disnu/controle-tv-lg) | O controle da TV LG vira mouse e microfone do PC | Só para os botões verde e vermelho |
| [tela-lgtv](https://github.com/disnu/tela-lgtv) | Tela inicial minimalista para TV LG com root | Não |

## Avisos

Testado em um PC com Windows 11, um ultrawide, a tela do notebook e uma TV LG. Projeto pessoal, use por sua conta e risco.
