# Hazzard Bass — *made by Hazzard*

Plugin VST3 de grave para FL Studio (Windows), com 4 controles:

| Controle | O que faz |
|---|---|
| **GRAVE** (gira) | Reforça o grave até +9 dB na faixa abaixo de ~110 Hz, com compressor interno e harmônicos que deixam o grave agressivo sem ficar barulhento. |
| **ON** (botão) | Liga o ganho do grave. |
| **OFF** (botão) | Desliga o ganho do grave (transição suave, sem estalo). |
| **SATURAÇÃO** (gira) | Satura só o grave (esquenta/suja). O volume é compensado automaticamente. |

![Hazzard Bass](docs/preview-on.png)

## Baixar o plugin pronto

1. Abra a aba **Actions** do repositório no GitHub.
2. Clique na última execução verde de **Build Hazzard Bass**.
3. Em **Artifacts**, baixe **HazzardBass-Windows-VST3**.
4. Siga o `COMO-INSTALAR.txt` que vem dentro do zip.

## Como funciona por dentro

```
entrada -> oversampling 4x -> divisor Linkwitz-Riley 110 Hz
                                   |                  |
                                 GRAVE              AGUDO (intocado)
                                   |
             [GRAVE] ganho + compressor + harmônicos (ON/OFF com crossfade)
                                   |
             [SATURAÇÃO] tanh assimétrico + compensação de volume (RMS)
                                   |
                         grave + agudo -> limitador suave -> saída
```

* O divisor Linkwitz-Riley soma de volta com resposta plana: com OFF e saturação em 0, o som sai igual ao que entrou (testado: ±0,005 dB).
* Oversampling 4x evita *aliasing* (chiado metálico) na saturação.
* Os parâmetros são suavizados (sem "zipper noise"), e o ON/OFF faz crossfade de 30 ms.
* O limitador de segurança é transparente até −1 dBFS.
* A latência (61 amostras a 48 kHz) é informada ao FL, que compensa sozinho.
* Proteções: NaN/Inf na entrada, denormals, blocos maiores que o anunciado, mono/estéreo, 44,1 a 192 kHz.

## Comparação com plugins open source / grátis

| | Hazzard Bass | Subhoofer (GPL) | BPB Bassaturator | Bass Enhancer (zazz, GPL) |
|---|---|---|---|---|
| Reforço de grave | ✅ knob | ✅ Sub Gain / Harmonics | ✅ | ✅ |
| Liga/desliga do ganho | ✅ botões ON/OFF | ❌ (usa bypass do DAW) | ❌ | ❌ |
| Saturação | ✅ knob | ✅ Sub Drive + algoritmos | ✅ 3 tipos | parcial |
| Compressor no grave ("não barulhento") | ✅ | ❌ | ❌ | ❌ |
| Volume compensado na saturação | ✅ automático | manual (Out Gain) | manual | manual |
| Oversampling | ✅ 4x | – | – | – |

As ideias de projeto (dividir em bandas, gerar harmônicos para o grave aparecer em caixas pequenas, saturação com tanh) são técnicas comuns em todos esses plugins. O código do Hazzard Bass foi escrito do zero.

## Compilar você mesmo

Requisitos: CMake 3.22+ e Visual Studio 2022 ou mais novo (Windows) ou GCC/Clang (Linux/macOS).

```bash
cmake -S . -B build
cmake --build build --config Release
```

Os testes automáticos de som (59 verificações) ficam em `tests/EngineTests.cpp`:

```bash
./build/HazzardBassTests_artefacts/Release/HazzardBassTests
```

## Licenças

Este projeto usa o framework [JUCE](https://juce.com) (licença AGPLv3 / JUCE Personal, gratuita para uso pessoal e não comercial) e o VST3 SDK da Steinberg (MIT).
