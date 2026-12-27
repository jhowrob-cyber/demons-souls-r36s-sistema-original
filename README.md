# Demon's Souls no R36S com o sistema original (ArkOS)

Adaptador que faz a **demo** de Demon's Souls (port des-vita, formato PortMaster/NextOS) abrir no R36S **sem trocar o ArkOS**, o kernel ou o driver de vídeo.

> **Este repositório não contém o jogo.** Você precisa já ter o pacote do port. Aqui estão só o adaptador e o código dele.

## Vídeo

Rodando no ArkOS original, com o contador em 30 FPS:

https://github.com/user-attachments/assets/7f75222d-157c-4536-8ee6-c12a0170329f

## Para quem serve

Para quem abre o jogo no ArkOS e ele fecha com este erro:

```
GXM_FATAL: rac_vk: ICD Vulkan ausente (VkResult 0)
```

Testado em um único aparelho: R36S (clone), RK3326, Mali-G31, ArkOS 02022025, kernel 4.4.189, driver Mali r13p0 (Vulkan 1.0.108), com PortMaster instalado. Em outros aparelhos ou sistemas, pode não funcionar.

## Passo a passo

### 1. Coloque o jogo no cartão
Na pasta `ports` do cartão (`/roms2/ports` ou `/roms/ports`) devem estar:

```
ports/
├── Demon's Souls.sh
└── demons-souls-vita/
```

### 2. Baixe o adaptador
Baixe o **[ADAPTADOR-DEMONS-SOULS-R36S-v2.zip](https://github.com/jhowrob-cyber/demons-souls-r36s-sistema-original/releases/latest)** na página de releases e extraia no PC. Dentro vêm o `Demons Souls TESTE v2.sh` e este tutorial em texto.

### 3. Copie para o R36S
Ponha o `Demons Souls TESTE v2.sh` na mesma pasta `ports`, ao lado de `Demon's Souls.sh`. Pode ser pelo cartão no PC ou pelo gerenciador de arquivos no navegador.

### 4. Abra o jogo
1. No R36S, atualize a lista de jogos ou reinicie.
2. Entre em **Ports**.
3. Abra **Demons Souls TESTE v2**. O ícone antigo, "Demon's Souls", continua dando erro.

A primeira abertura pode demorar, porque os shaders são refeitos para o seu driver.

### 5. Controles úteis
- **SELECT três vezes rápido:** menu de vídeo (formato da tela, limite e contador de FPS).
- **SELECT + START:** sai do jogo.

## Se não abrir

Veja o arquivo `RESULTADO-ADAPTADOR.txt`, criado na pasta `ports`:

| Mensagem | O que fazer |
|---|---|
| `nao achei a pasta demons-souls-vita com o jogo` | O jogo não está em `ports`. Refaça o passo 1. |
| `nao achei o lancador original do jogo` | Falta o `Demon's Souls.sh`. Copie-o de novo do pacote. |
| `biblioteca gravada com defeito` | O download veio incompleto ou alterado. Refaça o passo 2. |
| `nenhum driver Vulkan encontrado` | O driver Mali do seu sistema é diferente ou não tem Vulkan. |

Para pedir ajuda, abra uma *issue* e anexe esse arquivo.

## Como desfazer

Apague da pasta `ports`:

- `Demons Souls TESTE v2.sh`
- `RESULTADO-ADAPTADOR.txt`
- `demons-souls-vita/adaptador/`

O sistema e os arquivos do jogo não são alterados.

## Limites

- O pacote do port é só uma demo: criação de personagem, tutorial, Vanguard e Dragon God.
- No trecho do tutorial mostrado no vídeo, o contador ficou em 30 a 31 FPS, com o limite original de 30. Lutas e chefes ainda não foram medidos.
- Podem faltar efeitos ou objetos na tela.

## Como funciona

O jogo abre o driver Mali direto e procura `vk_icdNegotiateLoaderICDInterfaceVersion` e `vk_icdGetInstanceProcAddr`. O driver r13p0 não exporta os dois, então o jogo fecha antes mesmo de checar a versão do Vulkan.

O adaptador é uma pequena biblioteca ARM de 32 bits que fica entre o jogo e o driver:

- fornece essas funções e repassa as chamadas ao driver original;
- pede Vulkan 1.0 no lugar do 1.2;
- retira extensões e recursos que o driver não tem;
- converte o cabeçalho dos shaders SPIR-V 1.3 para 1.0;
- descarta o cache de pipelines feito para outro driver.

O lançador ativa o adaptador com `RAC_VK_LIBRARY` e usa `RAC_VK_DIRECT=0` e `RAC_VK_ZERO_COPY=0` para não depender de `dma-buf`.

## Compilar

Precisa de Python 3:

```
pip install ziglang
python montar.py
```

No Windows, `python montar.py --testar` também roda os testes com um driver simulado.

## Créditos

Adaptação para o ArkOS original feita por **jhowrob-cyber** e **Claude**, juntos:

- **[jhowrob-cyber](https://github.com/jhowrob-cyber)**: ideia, coleta dos logs e testes no R36S.
- **Claude (Anthropic)**: análise do erro, código do adaptador e lançador.

O port não é nosso: a demo é do projeto des-vita, e o pacote para portáteis é da equipe NextOS. Este repositório traz só o adaptador para o ArkOS.

## Aviso

Projeto de fãs, sem ligação com Sony, FromSoftware, NextOS, PortMaster ou ArkOS. Demon's Souls e as demais marcas pertencem aos seus donos. Use por sua conta e risco.
