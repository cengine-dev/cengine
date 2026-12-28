// Procura trechos parecidos em dois lugares, ignorando nomes e números.
//
//   node tools/copias.js ../cengine ../platform-theforge-common ../diorama ../arena
//   node tools/copias.js ../cengine@0.20.1 ../platform-theforge-common@0.31.1
//
// Cada pasta é um repositório git; `@tag` lê aquela versão sem trocar de checkout.
// `--janela=45` é o menor trecho que conta, em palavras e símbolos do código.
//
// Também compara cada arquivo com ele mesmo; a porcentagem do fim conta só outro arquivo.
//
// Ele aponta, e não decide: declarações de tipos parecidos também aparecem. Cada par
// precisa ser lido. Testes e `#include` ficam de fora.
const fs = require('fs'), path = require('path'), cp = require('child_process');

const args = process.argv.slice(2);
const opcao = args.find(a => a.startsWith('--janela='));
const JANELA = opcao ? Number(opcao.slice(9)) : 45;
const pastas = args.filter(a => !a.startsWith('--'));
if (!pastas.length || !(JANELA > 0)) {
  console.error('uso: node tools/copias.js [--janela=45] <repo>[@tag] ...');
  process.exit(2);
}

const PALAVRAS = new Set(('if else for while return const constexpr inline static struct class void bool float int '
  + 'auto switch case break continue nullptr NULL true false namespace template typename using enum').split(' '));

function simbolos(texto) {
  const limpo = texto.replace(/\/\*[\s\S]*?\*\//g, m => m.replace(/[^\n]/g, ' ')).replace(/\/\/.*/g, '');
  const saida = [];
  limpo.split('\n').forEach((linha, i) => {
    if (/^\s*#\s*include/.test(linha)) return;
    for (const [s] of linha.matchAll(/"[^"]*"|[A-Za-z_]\w*|\d[\w.]*|[^\s\w]/g)) {
      const t = /^[A-Za-z_]/.test(s) ? (PALAVRAS.has(s) ? s : 'I') : /^\d/.test(s) ? 'N' : s[0] === '"' ? 'S' : s;
      saida.push([t, i + 1]);
    }
  });
  return saida;
}

const arquivos = [];
for (const p of pastas) {
  const [, pasta, ref] = p.match(/^(.*?)(?:@([^@\\/]+))?$/);
  const git = (...a) => cp.execFileSync('git', a, { cwd: pasta, maxBuffer: 1 << 28 }).toString();
  const lista = ref ? git('ls-tree', '-r', '--name-only', ref) : git('ls-files', '-co', '--exclude-standard');
  const repo = path.basename(path.resolve(pasta));
  for (const f of new Set(lista.split('\n'))) {
    if (!/\.(h|hpp|cpp|fsl)$/.test(f) || /(^|\/)tests?\//.test(f)) continue;
    if (!ref && !fs.existsSync(path.join(pasta, f))) continue;
    const texto = ref ? git('show', `${ref}:${f}`) : fs.readFileSync(path.join(pasta, f), 'utf8');
    arquivos.push({ repo, nome: `${repo}/${f}`, t: simbolos(texto) });
  }
}

const chave = (f, i) => f.t.slice(i, i + JANELA).map(x => x[0]).join(' ');
const onde = new Map();
arquivos.forEach((f, n) => {
  for (let i = 0; i + JANELA <= f.t.length; i++) {
    const k = chave(f, i);
    if (!onde.has(k)) onde.set(k, []);
    onde.get(k).push([n, i]);
  }
});

// Por par de arquivos: quantos símbolos do primeiro existem no segundo, e o maior trecho.
const pares = new Map();
const repetido = arquivos.map(() => new Set());
arquivos.forEach((f, a) => {
  for (let i = 0; i + JANELA <= f.t.length; i++) {
    for (const [b, j] of onde.get(chave(f, i))) {
      if (b < a || (b === a && j < i + JANELA)) continue;
      const g = arquivos[b];
      const id = a + ':' + b;
      if (!pares.has(id)) pares.set(id, { a, b, cobre: new Set(), maior: 0, de: '', ate: '' });
      const par = pares.get(id);
      for (let q = 0; q < JANELA; q++) {
        par.cobre.add(i + q);
        if (b !== a) {
          repetido[a].add(i + q);
          repetido[b].add(j + q);
        }
      }
      if (i && j && f.t[i - 1][0] === g.t[j - 1][0]) continue; // o meio de um trecho já medido
      let n = 0;
      while ((b !== a || i + n < j) && i + n < f.t.length && j + n < g.t.length && f.t[i + n][0] === g.t[j + n][0]) n++;
      if (n > par.maior) {
        par.maior = n;
        par.de = `${f.t[i][1]}-${f.t[i + n - 1][1]}`;
        par.ate = `${g.t[j][1]}-${g.t[j + n - 1][1]}`;
      }
    }
  }
});

console.log('parecido  maior trecho');
for (const p of [...pares.values()].sort((x, y) => y.cobre.size - x.cobre.size)) {
  console.log(`${String(p.cobre.size).padStart(8)}  ${String(p.maior).padStart(4)}  `
    + `${arquivos[p.a].nome}:${p.de}  ${arquivos[p.b].nome}:${p.ate}`);
}
console.log('\nrepositorio: simbolos que tambem existem em outro arquivo / total');
for (const r of new Set(arquivos.map(f => f.repo))) {
  let rep = 0, tot = 0;
  arquivos.forEach((f, n) => { if (f.repo === r) { rep += repetido[n].size; tot += f.t.length; } });
  console.log(`  ${r}: ${rep} / ${tot} (${(100 * rep / tot).toFixed(1)}%)`);
}
