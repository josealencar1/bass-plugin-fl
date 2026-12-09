# Subforge — *made by Hazzard*

Plugin VST3 de grave para FL Studio (Windows): reforço de grave agressivo sem ficar barulhento,
liga/desliga do ganho, saturação com 3 tipos, sub-grave, harmônicos, punch, duck por sidechain,
analisador de espectro e presets. Vem com o **Subforge Manager**, que instala, atualiza e desinstala o plugin.

![Subforge](docs/preview-on.png)

## Instalar (para quem só quer usar)

1. Abra a página **[Releases](../../releases/latest)** e baixe o `SubforgeManager.exe`.
2. Abra e clique em **INSTALAR**.
3. No FL Studio: *Options › Manage plugins › Find installed plugins* e coloque o **Subforge** no mixer.

Atualizações chegam sozinhas: o Manager avisa ao ligar o PC e o plugin mostra um aviso no rodapé.
Para remover: **DESINSTALAR** no Manager, ou *Configurações › Aplicativos › Subforge*.

![Subforge Manager](docs/manager.png)

## Controles

| Controle | O que faz |
|---|---|
| **GRAVE** | Reforça o grave até +9 dB com compressor interno e "mordida" harmônica. |
| **ON / OFF** | Liga/desliga o ganho do grave (crossfade sem estalo). |
| **SATURAÇÃO** + Válvula/Fita/Fuzz | Satura só o grave, com volume compensado automaticamente. |
| **SUB** | Gerador de sub-grave uma oitava abaixo. |
| **HARMÔNICOS** | Faz o grave aparecer em celular, fone e caixas pequenas. |
| **COR** | Tipo dos harmônicos: redondo e quente (esquerda) até rasgado e cortante (direita). |
| **PUNCH** | Realça o ataque (+) ou a sustentação (−) do grave. |
| **DUCK** | Abaixa o grave quando o bumbo bate (entrada de sidechain). |
| **FREQUÊNCIA** | Ponto de corte do grave, 60–250 Hz (também arrastável no analisador). |
| **MIX / SAÍDA** | Paralelo e volume final. |
| **MONO / OUVIR GRAVE** | Grave em mono; escutar só o grave. |
| **Presets, A/B, tamanho da janela** | 21 presets por tipo de som (Peso embaixo, Aparecer no celular, Distorção, Ataque, Bumbo e baixo, Mixagem), botão **SALVAR** com seção **Meus presets** separada, A/B, janela redimensionável. |

## Como funciona por dentro

```
entrada -> oversampling 4x -> divisor Linkwitz-Riley (FREQUÊNCIA)
                                   |                  |
                                 GRAVE              AGUDO (intocado)
                                   |
       ganho + compressor + harmônicos (ON/OFF) -> SUB -> PUNCH
                                   |
       saturação (válvula/fita/fuzz) + compensação RMS -> DUCK -> MONO
                                   |
               grave + agudo -> MIX -> SAÍDA -> limitador suave
```

* Com OFF e tudo zerado o som sai idêntico ao original (testado: ±0,005 dB).
* Oversampling 4x evita aliasing; parâmetros suavizados; latência informada ao FL.
* 100 testes automáticos de som (`tests/EngineTests.cpp`) e validação com pluginval nível 10 em Windows e Linux.

## Comparação

| | Subforge | Subhoofer (GPL) | BPB Bassaturator |
|---|---|---|---|
| Reforço de grave | ✅ | ✅ | ✅ |
| Liga/desliga do ganho | ✅ | ❌ | ❌ |
| Saturação com tipos | ✅ 3 | ✅ | ✅ 3 |
| Gerador de sub | ✅ | ✅ | ❌ |
| Harmônicos (psicoacústico) | ✅ | ✅ | ❌ |
| Compressor no grave | ✅ | ❌ | ❌ |
| Duck por sidechain | ✅ | ❌ | ❌ |
| Analisador | ✅ | ❌ | ❌ |
| Atualização automática | ✅ | ❌ | ❌ |

As técnicas (divisão em bandas, harmônicos, saturação) são comuns a esses plugins; o código do Subforge foi escrito do zero.

## Publicar uma atualização

1. Aumente a versão em `CMakeLists.txt` (`project(Subforge VERSION x.y.z)`).
2. Envie para o branch `main`. O GitHub Actions compila, testa e cria a Release `vx.y.z` com
   `Subforge-VST3-Windows.zip` e `SubforgeManager.exe`. Todo mundo com o Manager recebe o aviso.

## Compilar

```bash
cmake -S . -B build
cmake --build build --config Release
./build/SubforgeTests_artefacts/Release/SubforgeTests
```

## Licenças

[JUCE](https://juce.com) (AGPLv3 / JUCE Personal), VST3 SDK da Steinberg (MIT) e a fonte Montserrat (SIL OFL, `Resources/fonts/OFL-Montserrat.txt`).
