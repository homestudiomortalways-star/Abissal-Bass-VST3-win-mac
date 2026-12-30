# Abissal Baixo

Plugin de baixo para metal extremo, companheiro do Abissal de guitarra.

## Compilar no GitHub
1. Crie um repositório e envie o conteúdo desta pasta, incluindo `.github` (pasta oculta).
2. Abra a aba **Actions** e espere "Compilar Abissal Baixo" terminar.
3. Baixe o artefato do seu sistema.

## Instalar no Reaper
Copie a pasta `Abissal Baixo.vst3` para:
- Windows: `C:\Program Files\Common Files\VST3`
- macOS: `~/Library/Audio/Plug-Ins/VST3`
- Linux: `~/.vst3`

Depois: Options > Preferences > Plug-ins > VST > Re-scan.
No macOS, se o sistema bloquear: `xattr -dr com.apple.quarantine "~/Library/Audio/Plug-Ins/VST3/Abissal Baixo.vst3"`
(troque `~` pelo caminho completo da sua pasta de usuário).

## Como usar
- Use o DI do baixo numa trilha mono, sem outro amp antes.
- **Entrada**: ajuste até as notas fortes baterem perto de -12 dBFS; suba o **Gate** só o necessário.
- **Divisão**: abaixo dela o som fica limpo e comprimido (painel Subgrave); acima passa pelo pedal, cabeçote e caixa.
- **Encaixe**: abre espaço para a guitarra.
- **Caixa**: a interna, ou um IR seu (atua só na parte distorcida).

## Casar com o Abissal
- Comece com o preset de mesmo nome nos dois.
- Ajuste o baixo com a guitarra tocando junto, nunca só no solo.
- Se embolar: mais Encaixe ou menos Graves.
- Se o baixo sumir: mais Ganho e um pouco de 750 Hz.
