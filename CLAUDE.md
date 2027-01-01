# Guia para o Claude: botão "TV no HDMI"

Fale com a pessoa na língua dela, em termos simples. Ela pode não ser técnica. Faça você o que der e deixe para ela só o que precisa das mãos dela.

## Comece perguntando

Diga em uma frase o que este projeto faz: um botão no Windows que joga a imagem do PC só para a TV e traz de volta. Depois pergunte, em uma mensagem só:

1. O PC é Windows e está ligado na TV por HDMI? Sem isso, este projeto não serve.
2. A TV é uma **LG com webOS**? Se for, ofereça também, explicando cada um em uma linha:
   - **[controle-tv-lg](https://github.com/disnu/controle-tv-lg)**: o controle da TV vira mouse e microfone do PC. Precisa de root na TV.
   - **[tela-lgtv](https://github.com/disnu/tela-lgtv)**: tela inicial limpa, sem anúncios, com YouTube sem anúncios e Nuvio. Precisa de root na TV.

   Diga que root é por conta e risco dela e que nem todo modelo aceita. Se a TV não for LG, não ofereça: os dois não funcionam nela.

Se quiser mais de um, instale nesta ordem, terminando e testando cada um antes do próximo:

1. root na TV ([ROOT.md](https://github.com/disnu/tela-lgtv/blob/main/ROOT.md)), se for usar a tela ou o controle;
2. [tela-lgtv](https://github.com/disnu/tela-lgtv);
3. [tv-no-hdmi](https://github.com/disnu/tv-no-hdmi);
4. [controle-tv-lg](https://github.com/disnu/controle-tv-lg).

Clone cada projeto na própria pasta e siga o CLAUDE.md dele. Reaproveite o que a pessoa já respondeu (IP da TV, chave SSH, número do HDMI, nome da TV). Um "não" para um projeto encerra o assunto: não ofereça de novo.

## Instalar

O Windhawk não tem instalação por comando: a pessoa faz a parte da janela, e você guia um passo por vez.

1. Veja se já existe: `Test-Path "$env:ProgramFiles\Windhawk\windhawk.exe"`. Se não, explique o que é e peça um sim para instalar: `winget install --id RamenSoftware.Windhawk -e`. O Windows pede a permissão de administrador; quem aceita é a pessoa.
2. Copie o código para a área de transferência, na pasta do projeto (avise que isso substitui o que estiver copiado):

   ```powershell
   Get-Content -Raw -Encoding UTF8 tv-no-hdmi.wh.cpp | Set-Clipboard
   ```

   Sem o `-Encoding UTF8`, os acentos estragam.
3. Peça para a pessoa: abrir o Windhawk, clicar em **Create a New Mod**, clicar no código de exemplo, Ctrl+A, Ctrl+V, **Compile Mod** e depois **Exit Editing Mode**. O mod deve aparecer ligado na lista.
4. Os ajustes ficam na aba **Settings** do mod. Depois de mudar, é preciso salvar.
5. O nome da TV vem de Configurações > Tela, ou deste comando, com a TV ligada e o cabo no lugar:

   ```powershell
   Get-CimInstance -Namespace root\wmi -ClassName WmiMonitorID | ForEach-Object { if ($_.UserFriendlyName) { -join [char[]]($_.UserFriendlyName -ne 0) } }
   ```

Para confirmar que carregou: `(Get-Process explorer).Modules.ModuleName | Where-Object { $_ -like 'local@*' }`.

Para atualizar, a pessoa abre o mod que já tem, edita, cola o código novo e compila. Não crie um segundo mod igual: os dois brigariam.

## Testar

Avise que as telas vão apagar por uns segundos. Peça para a pessoa clicar no botão ao lado do relógio e clicar de novo para voltar. **Ctrl+Alt+F12** também volta, e **Windows+P** é a saída de emergência. Não troque as telas sem avisar.

## Se algo falhar

| Sintoma | O que ver |
|---|---|
| O botão não aparece | Está na setinha da barra? O mod está ligado no Windhawk? O comando de confirmação acima mostra o mod? |
| "Não achei a TV no HDMI" | TV ligada e na entrada do PC? O ajuste do nome bate com o **começo** do nome que o Windows mostra? |
| O clique não faz nada | Versão 1.0 tinha esse defeito depois de ligar o PC. Atualize |
| Vai para a TV e volta sozinho | A TV não respondeu em 1,5 s. Veja o cabo e a entrada |
| A imagem sai da TV quando o carregador falha | Versões antes da 1.3 tinham esse defeito. Atualize. Se a energia pisca muito, veja também o carregador e a tomada |
| Não compila | O código colou inteiro, com os acentos certos? |

Os registros do mod aparecem no Windhawk: nos detalhes do mod, aba avançada, ligue o log e abra a saída.

Se você corrigir algo para o PC da pessoa, mude só na cópia dela e conte o que mudou.

## Como funciona

Usa `SetDisplayConfig`. Ao ligar, guarda a posição dos monitores e deixa só a TV, e salva isso no Windows. Precisa salvar: quando a energia do notebook pisca, o Windows refaz as telas pelo que está salvo, e sem isso a imagem sairia da TV. Para ninguém ficar preso na TV, ele salva os monitores de novo quando o PC desliga, reinicia ou hiberna, e quando a TV some e volta. Ao desligar o botão, aplica o que guardou. Outros programas pedem a troca pela mensagem `TvNoHdmi.Trocar` (veja o README).
