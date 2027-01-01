// Escreve `docs/api/`: as assinaturas publicas de cada modulo, com a primeira frase de cada comentario. Serve para usar
// uma peca sem abrir o cabecalho, que tem de tres a quatro vezes o tamanho.
//
//   node tools/api.js                escreve na cengine
//   node tools/api.js <repo>         escreve noutro repositorio, que diz os modulos em `docs/api/modulos.json`
//   node tools/api.js --conferir     nao escreve: sai com 1 se algum arquivo esta velho. A CI roda assim
const fs = require('fs'), path = require('path');

const args = process.argv.slice(2);
const conferir = args.includes('--conferir');
const raiz = path.resolve(args.find(a => !a.startsWith('--')) || path.join(__dirname, '..'));
const saida = path.join(raiz, 'docs', 'api');

/// { nome: [cabecalhos] }, com caminhos a partir da raiz.
function modulos() {
  const lista = path.join(saida, 'modulos.json');
  if (fs.existsSync(lista)) return JSON.parse(fs.readFileSync(lista, 'utf8'));
  const tudo = {};
  const juntar = (nome, pasta) => {
    tudo[nome] = fs.readdirSync(path.join(raiz, pasta)).filter(f => f.endsWith('.hpp')).sort().map(f => pasta + '/' + f);
  };
  juntar('core', 'core/include/cengine/core');
  for (const m of fs.readdirSync(path.join(raiz, 'modules')).sort()) juntar(m, `modules/${m}/include/cengine/${m}`);
  return tudo;
}

/// Ate o fim da primeira frase.
function frase(texto) {
  const limpo = texto.replace(/\s+/g, ' ').replace(/@brief |@p /g, '').trim();
  const m = limpo.match(/^.*?[.!?:](?= [A-Z*`0-9(]|$)/);
  return (m ? m[0] : limpo).replace(/[:;]$/, '.');
}

/// Parte o texto em comentarios e codigo, sem se confundir com aspas.
function pedacos(t) {
  const fora = [];
  let i = 0, cod = '';
  const fechar = () => { if (cod) fora.push({ codigo: cod }); cod = ''; };
  while (i < t.length) {
    if (t.startsWith('//', i)) {
      let j = t.indexOf('\n', i); if (j < 0) j = t.length;
      const aoLado = !/(^|\n)[ \t]*$/.test(cod);
      fechar(); fora.push({ comentario: t.slice(i, j).replace(/^\/\/[\/!]?<?/, '').trim(), aoLado, doc: !/^\/\/\s*(---|##|===)/.test(t.slice(i, j)) }); i = j;
    } else if (t.startsWith('/*', i)) {
      const j = t.indexOf('*/', i) + 2;
      fechar(); fora.push({ comentario: t.slice(i + 2, j - 2).split('\n').map(l => l.replace(/^\s*\*+ ?/, '').trim()).join('\n').trim().split(/\n\s*\n/)[0], aoLado: false, doc: true }); i = j;
    } else if (t[i] === '"') {
      let j = i + 1; while (t[j] !== '"') j += t[j] === '\\' ? 2 : 1;
      cod += t.slice(i, j + 1); i = j + 1;
    } else if (t[i] === "'" && /[^0-9a-fA-F]$/.test(cod)) {
      let j = i + 1; while (t[j] !== "'") j += t[j] === '\\' ? 2 : 1;
      cod += t.slice(i, j + 1); i = j + 1;
    } else cod += t[i++];
  }
  fechar();
  return fora;
}

/// O texto do topo do arquivo: o primeiro bloco `//` antes de qualquer declaracao, ate o segundo titulo.
function topo(t) {
  const linhas = t.split('\n'), bloco = [];
  for (const l of linhas) {
    if (/^\/\/(?!\/)/.test(l)) bloco.push(l.replace(/^\/\/ ?/, ''));
    else if (/^\s*(#|$)/.test(l)) { if (bloco.length) break; }
    else break;
  }
  const fim = bloco.findIndex(l => l.startsWith('## '));
  return (fim >= 0 ? bloco.slice(0, fim) : bloco).join('\n').trim();
}

/// As declaracoes: sem corpo de funcao, sem parte privada, sem `namespace` de detalhe.
function resumo(t) {
  const fora = [];
  let nota = [], frente = '', pilha = [], pular = 0;
  const visivel = () => pilha.every(p => p.visivel);
  const recuo = () => '    '.repeat(pilha.filter(p => p.tipo !== 'namespace').length);
  const soltar = (texto) => {
    const limpo = texto.replace(/\[\[nodiscard(\("[^"]*"\))?\]\]\s*/g, '').replace(/\s+/g, ' ').replace(/\( /g, '(').trim();
    if (!limpo || !visivel()) { nota = []; return; }
    if (nota.length) fora.push(recuo() + '/// ' + frase(nota.join(' ')));
    nota = [];
    fora.push(recuo() + limpo);
  };
  for (const p of pedacos(t.replace(/^[ \t]*#.*(\\\n.*)*$/gm, ''))) {
    if (p.comentario !== undefined) {
      if (pular) continue;
      if (p.aoLado && fora.length && !frente.trim()) {
        if (visivel() && p.comentario && !p.comentario.startsWith('namespace') && !fora[fora.length - 1].includes(' // ')) fora[fora.length - 1] += ' // ' + frase(p.comentario);
      } else if (!frente.trim() && p.doc) nota.push(p.comentario);
      continue;
    }
    for (let i = 0; i < p.codigo.length; ++i) {
      const c = p.codigo[i];
      if (pular) { pular += c === '{' ? 1 : c === '}' ? -1 : 0; if (!pular) frente = ''; continue; }
      if (c === '\n' && !frente.trim() && /\n[ \t]*\n/.test(p.codigo.slice(Math.max(0, i - 20), i + 1))) nota = [];
      if (c === '{') {
        const d = frente.trim();
        if (/^(inline )?namespace\b/.test(d)) {
          pilha.push({ tipo: 'namespace', visivel: !/detalhe|detail/.test(d) && d !== 'namespace' }); frente = ''; nota = [];
        } else if (/^(template ?<[^{]*> )?(class|struct|enum|union)\b/.test(d.replace(/\s+/g, ' ')) && !/\)\s*(const)?$/.test(d)) {
          if (/^enum/.test(d)) { // inteiro numa linha
            let j = p.codigo.indexOf('}', i), corpo = '';
            if (j < 0) { const ve = visivel(); if (ve) soltarAbertura(d); pilha.push({ tipo: 'enum', visivel: ve }); frente = ''; continue; }
            corpo = p.codigo.slice(i + 1, j).replace(/\s+/g, ' ').trim();
            frente += '{ ' + corpo + ' }'; i = j; continue;
          }
          const mostra = visivel();
          if (mostra) soltarAbertura(d);
          pilha.push({ tipo: 'classe', visivel: mostra, acesso: /\bclass\b/.test(d) ? false : true });
          frente = '';
          if (/\bclass\b/.test(d)) pilha[pilha.length - 1].visivel = false;
        } else if (/\)[^=]*$/.test(d) && !/=\s*$/.test(d)) { // corpo de funcao
          soltar(d.replace(/\)\s*:\s*[^:].*$/s, ')') + ';'); pular = 1;
        } else { // valor inicial
          let fundo = 1, j = i + 1;
          while (fundo && j < p.codigo.length) { fundo += p.codigo[j] === '{' ? 1 : p.codigo[j] === '}' ? -1 : 0; ++j; }
          frente += p.codigo.slice(i, j); i = j - 1;
        }
      } else if (c === '}') {
        const topoDaPilha = pilha.pop();
        if (topoDaPilha && topoDaPilha.tipo === 'enum' && visivel()) { if (frente.trim()) fora.push(recuo() + '    ' + frente.replace(/\s+/g, ' ').trim()); fora.push(recuo() + '};'); }
        else if (topoDaPilha && topoDaPilha.tipo === 'classe' && visivel()) { fora.push(recuo() + '};'); }
        frente = ''; nota = [];
      } else if (c === ';') { if (frente.trim()) soltar(frente + ';'); frente = ''; nota = []; }
      else if (c === ':' && /^\s*(public|private|protected)\s*$/.test(frente)) {
        const k = pilha[pilha.length - 1];
        k.visivel = /public/.test(frente) && pilha.slice(0, -1).every(x => x.visivel);
        frente = ''; nota = [];
      } else if (c === ',' && pilha.length && pilha[pilha.length - 1].tipo === 'enum') {
        if (visivel()) { if (nota.length) fora.push(recuo() + '/// ' + frase(nota.join(' '))); fora.push(recuo() + frente.replace(/\s+/g, ' ').trim() + ','); } nota = []; frente = '';
      } else frente += c;
    }
  }
  function soltarAbertura(d) {
    if (nota.length) fora.push(recuo() + '/// ' + frase(nota.join(' ')));
    nota = [];
    fora.push(recuo() + d.replace(/\s+/g, ' ') + ' {');
  }
  // O que e declarado em cima e definido embaixo, no mesmo arquivo, aparece uma vez.
  const vistos = new Set();
  const nova = l => { if (!/\);$/.test(l)) return true; const k = l.replace(/\b(inline|const) /g, ''); return !vistos.has(k) && vistos.add(k); };
  return fora.filter(nova).filter(l => !/^\s*(using |friend |static_assert|extern "C"|.*= (default|delete);$)/.test(l) && !/^\s*(class|struct) \w+;/.test(l));
}
// Os cabecalhos do casco abrem contando a historia da peca, que aqui nao serve.
const paragrafos = fs.existsSync(path.join(saida, 'modulos.json')) ? 1 : 3;
let velhos = 0;
for (const [nome, arquivos] of Object.entries(modulos())) {
  let texto = `# ${nome}\n\nGerado por \`tools/api.js\` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.\n`;
  for (const a of arquivos) {
    const fonte = fs.readFileSync(path.join(raiz, a), 'utf8').replace(/\r/g, '');
    const decl = resumo(fonte);
    if (!decl.length) continue;
    const cabeca = topo(fonte);
    texto += `\n## ${a}\n\n` + (cabeca ? cabeca.split(/\n\n/).slice(0, paragrafos).map(p => /^ {4}/.test(p) ? '```cpp\n' + p.replace(/^ {4}/gm, '') + '\n```' : p).join('\n\n') + '\n\n' : '') + '```cpp\n' + decl.join('\n') + '\n```\n';
  }
  const onde = path.join(saida, nome + '.md');
  const tem = fs.existsSync(onde) ? fs.readFileSync(onde, 'utf8').replace(/\r/g, '') : '';
  if (tem === texto) continue;
  ++velhos;
  if (conferir) console.error(`${path.relative(raiz, onde)} esta velho: rode node tools/api.js`);
  else { fs.mkdirSync(saida, { recursive: true }); fs.writeFileSync(onde, texto); }
}
process.exit(conferir && velhos ? 1 : 0);
