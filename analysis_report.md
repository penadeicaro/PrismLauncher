# Relatório de Análise Técnica - A Monster Among

Este documento detalha as áreas identificadas como defasadas ou ineficientes no código original do jogo "A Monster Among".

## 1. Tecnologias Defasadas

### 1.1 Firebase SDK Compat (v9 Compat)
O código utiliza a versão 9.23.0 do Firebase, porém faz uso das bibliotecas `compat`. Isso significa que, embora esteja em uma versão recente, ele utiliza a API legada (estilo v8).
- **Problema:** O SDK modular (v9+) permite tree-shaking, resultando em um bundle muito menor e uma sintaxe mais moderna e funcional.
- **Sugestão:** Migrar para a API Modular do Firebase.

### 1.2 Uso de AudioContext Legado
Embora o código tenha um sistema de desbloqueio de áudio, ele ainda utiliza padrões de fallback como `window.webkitAudioContext` que são desnecessários em navegadores modernos que suportam a API padrão há anos.

## 2. Ineficiências de Performance e Dados

### 2.1 Truncamento de Log Ineficiente (`_devlog`)
A função `devlog` tenta manter o histórico em 200 entradas da seguinte forma:
```javascript
db.ref('_devlog').once('value', snap => {
  if(snap.numChildren && snap.numChildren() > 200){
    const keys = Object.keys(snap.val()||{});
    keys.slice(0, keys.length-200).forEach(k=> db.ref(`_devlog/${k}`).remove().catch(()=>{}));
  }
});
```
- **Problema:** Esta abordagem baixa **todas** as entradas do log para o cliente apenas para decidir quais deletar. Se o log crescer acidentalmente, o custo de banda e processamento será alto.
- **Sugestão:** Usar uma query limitada (`limitToFirst`) para identificar apenas as entradas antigas a serem removidas.

### 2.2 Sincronização do Cronômetro em 3 Etapas
O host executa três operações no banco de dados para iniciar o timer:
1. `set` com `ServerValue.TIMESTAMP`.
2. `get` para ler o valor resolvido pelo servidor.
3. `set` novamente com o valor final somado à duração.
- **Problema:** Três viagens de ida e volta (roundtrips) ao servidor causam latência desnecessária.
- **Sugestão:** Utilizar o offset de tempo do servidor (`_serverOffset`) já calculado para definir o tempo final em uma única operação de escrita.

### 2.3 Manipulação Pesada de DOM com `innerHTML`
As funções `renderLobby`, `renderVoteGrid` e `renderResultado` reconstroem listas inteiras do zero usando `container.innerHTML = ''` e concatenação de strings dentro de loops.
- **Problema:** Isso causa "layout thrashing" e é ineficiente em termos de performance, além de dificultar a manutenção de estados de foco ou animações em andamento.
- **Sugestão:** Utilizar `DocumentFragment`, `createElement` ou técnicas de atualização granular.

## 3. Arquitetura de Código

### 3.1 Poluição do Escopo Global
O código utiliza dezenas de variáveis globais (`ME`, `SALA`, `_info`, `_votos`, etc.).
- **Problema:** Dificulta o rastreamento de mudanças de estado e aumenta o risco de colisões de nomes ou bugs difíceis de depurar.
- **Sugestão:** Encapsular o estado do jogo em um único objeto de estado.

### 3.2 Lógica de IDs Redundante (`idKey`)
A função `idKey` substitui hifens por underscores nos IDs do Firebase.
- **Problema:** O Firebase suporta hifens nativamente em suas chaves. Essa transformação adiciona complexidade desnecessária e exige conversão constante (`keyToId`).
- **Sugestão:** Utilizar os UIDs do Firebase diretamente como chaves.
