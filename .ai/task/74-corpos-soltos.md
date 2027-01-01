# 74 - Corpos soltos

- **Status:** in-progress, à espera do dono
- **Aberta em:** 2027-01-01
- **Entrega:** 0.50.0, EXPERIMENTAL
- **Ficha:** [corpos soltos](../../docs/fisica.md)

O dono pediu para melhorar a física. Até aqui a engine só respondia se duas formas se tocam: nada tinha massa. O módulo `physics3d`
traz caixas, bolas e cápsulas que caem, tombam, empilham e dormem. Quem anda continua no `walk`.

## Decisões

- **Módulo à parte,** e não na `collision3d`: quem só anda e atira não paga nada.
- **Escrita aqui, e não a Jolt.** Usa o mesmo `Solids`, o mesmo `Mover` e o mesmo `Index`, sem dependência nova. Se um jogo pedir
  dobradiça, tecido ou milhares de corpos acordados, a conta muda e a Jolt volta à mesa.
- **Quatro meios-passos por passo, com contato macio,** que é o método da Box2D 3.
- **O lugar fixo tem a última palavra:** espremido entre um elevador e outro corpo, ninguém atravessa o chão.

## O que custou achar

- A pilha nunca dormia: cada passo zerava o relógio de quem já estava acordado.
- A torre alta balançava sem fim. Quase parado, o corpo freia mais.
- A caixa tropeçava na emenda entre dois blocos do chão.

## Falta

- Um jogo que use. Só então deixa de ser experimental. Candidato: barris na arena.
- Dobradiça, e personagem levado pelo corpo em que pisa.
