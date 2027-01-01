// Compara duas medidas do mesmo jogo (`cengine-profile.txt`), linha a linha. Ver docs/medir.md.
//
//   node tools/comparar-medidas.js antes.txt depois.txt
//   node tools/comparar-medidas.js --limite=10 antes.txt depois.txt    (sai com 1 se algo piorou mais que isso)
//
// Compara o p50, que um engasgo solto nao muda, e mostra o p99, que e onde o engasgo aparece. Diferenca menor que
// 0,05 ms e acaso, e nao conta como piora.
const fs = require('fs');

const args = process.argv.slice(2);
const opcao = args.find(a => a.startsWith('--limite='));
const limite = opcao ? Number(opcao.slice(9)) : null;
const arquivos = args.filter(a => !a.startsWith('--'));
if (arquivos.length !== 2 || Number.isNaN(limite)) {
  console.error('uso: node tools/comparar-medidas.js [--limite=10] antes.txt depois.txt');
  process.exit(2);
}

function ler(arquivo) {
  const linhas = fs.readFileSync(arquivo, 'utf8').split(/\r?\n/);
  if (!linhas[0].startsWith('cengine-profile 1')) {
    console.error(arquivo + ' nao e uma medida da cengine');
    process.exit(2);
  }
  const tudo = new Map(), pais = [];
  for (const linha of linhas.slice(1)) {
    const m = linha.match(/^( *)(\S.*?) +(-?[\d.]+) +(-?[\d.]+) +(-?[\d.]+) +(-?[\d.]+) +(-?[\d.]+)(?: +[\d.]+)?$/);
    if (!m) continue;
    // O caminho inteiro, porque o mesmo nome pode estar dentro de dois trechos.
    const fundo = m[1].length / 2;
    pais.length = fundo;
    pais[fundo] = m[2];
    tudo.set(pais.join(' > '), { nome: m[1] + m[2], p50: Number(m[4]), p99: Number(m[6]) });
  }
  return tudo;
}

const [antes, depois] = arquivos.map(ler);
const n = (v, t) => v.toFixed(3).padStart(t);
console.log('p50'.padStart(54) + 'p99'.padStart(33));
console.log(''.padEnd(32) + 'antes'.padStart(10) + 'depois'.padStart(10) + 'antes'.padStart(20) + 'depois'.padStart(10));
let pioras = 0;
for (const [caminho, d] of depois) {
  const a = antes.get(caminho);
  if (!a) { console.log(d.nome.padEnd(32) + 'novo'.padStart(10) + n(d.p50, 10) + ''.padStart(20) + n(d.p99, 10)); continue; }
  const dif = d.p50 - a.p50, porCento = a.p50 > 0 ? 100 * dif / a.p50 : 0;
  const mudou = Math.abs(dif) >= 0.05;
  const piorou = limite !== null && mudou && porCento > limite;
  pioras += piorou ? 1 : 0;
  console.log(d.nome.padEnd(32) + n(a.p50, 10) + n(d.p50, 10) + (mudou ? (dif > 0 ? '+' : '') + porCento.toFixed(0) + '%' : '').padStart(8)
    + n(a.p99, 12) + n(d.p99, 10) + (piorou ? '  <- piorou' : ''));
}
for (const [caminho, a] of antes) if (!depois.has(caminho)) console.log(a.nome.padEnd(32) + n(a.p50, 10) + 'sumiu'.padStart(10));
process.exit(pioras ? 1 : 0);
