# 76 - Usar sem ler o código

- **Status:** in-progress, à espera do dono
- **Aberta em:** 2027-01-01
- **Entrega:** 0.50.0, e casco 0.56.0

O dono quer que outro prompt faça um jogo sem carregar tudo. São três camadas, e cada uma só se abre se a de cima não bastou:

1. **`AGENTS.md`:** uma página. Que peça resolve o quê, o que vale em toda parte, e o que não existe.
2. **A ficha em `docs/`:** como usar uma peça, com números e cuidados.
3. **`docs/api/`:** as assinaturas, geradas do cabeçalho por `tools/api.js`. A CI recusa se ficaram velhas.

E um jogo para começar: `tools/novo-jogo.js`, no casco, com o `modelo/`.

O `CLAUDE.md` de cada repositório só aponta para o `AGENTS.md`, que outros agentes também leem.

## Falta

- Ninguém fez um jogo com isso ainda. A prova é um prompt novo, sem esta conversa, a partir do `modelo/`.
- As peças 2D, o `routing`, o `scene3d` e a animação não têm ficha: têm o `README.md` ou a API.
