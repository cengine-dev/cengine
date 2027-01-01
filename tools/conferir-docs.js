// A documentacao de um repositorio ainda aponta para o que existe?
//
//   node tools/conferir-docs.js [repo]
//
// Confere os links para arquivos em `AGENTS.md`, `README.md` e `docs/`, e que toda ficha e todo modulo da `docs/api/`
// aparecem no `AGENTS.md`: peca que nao esta la ninguem acha. Sai com 1 se algo falta.
const fs = require('fs'), path = require('path');

const raiz = path.resolve(process.argv[2] || path.join(__dirname, '..'));
const agentes = fs.readFileSync(path.join(raiz, 'AGENTS.md'), 'utf8');
const fichas = fs.readdirSync(path.join(raiz, 'docs')).filter(f => f.endsWith('.md'));
const modulos = fs.readdirSync(path.join(raiz, 'docs/api')).filter(f => f.endsWith('.md')).map(f => f.slice(0, -3));
const faltas = [];

for (const a of ['AGENTS.md', 'README.md', ...fichas.map(f => 'docs/' + f)]) {
  const texto = fs.readFileSync(path.join(raiz, a), 'utf8').replace(/```[\s\S]*?```/g, '');
  for (const [, alvo] of texto.matchAll(/\]\(([^)#\s]+)[^)]*\)/g)) {
    if (/^[a-z]+:/.test(alvo)) continue;
    const onde = path.resolve(raiz, path.dirname(a), alvo);
    // O repositorio ao lado pode nao estar nesta maquina.
    const fora = path.relative(raiz, onde).startsWith('..');
    if (!fs.existsSync(onde) && !(fora && !fs.existsSync(path.join(raiz, '..', path.relative(path.join(raiz, '..'), onde).split(path.sep)[0])))) faltas.push(`${a}: ${alvo} nao existe`);
  }
}
for (const f of fichas) if (!agentes.includes(`docs/${f}`)) faltas.push(`AGENTS.md: falta a ficha docs/${f}`);
for (const m of modulos) if (!agentes.includes('`' + m + '`')) faltas.push(`AGENTS.md: falta o modulo ${m}`);

faltas.forEach(f => console.error(f));
process.exit(faltas.length ? 1 : 0);
