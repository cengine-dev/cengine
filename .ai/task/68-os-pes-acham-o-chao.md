# 68 - Os pés acham o chão

- **Status:** done, visto em 2026-12-31 na cena 23 do `diorama`
- **Categoria:** Mecanismo 3D
- **Roteiro:** [pés na ladeira](../roteiro-pes-na-ladeira.md), etapa 3
- **Precisa da** [67](67-uma-perna-que-alcanca.md)

`Feet`, em `collision3d/Feet.hpp`. As quatro quinas da sola e o tornozelo procuram chão por perto. O pé fica por cima do mais
alto, com a inclinação média, e a altura que ele tem na animação se soma à do chão.

- **O corpo desce só o que falta** para a perna alcançar. Desce depressa e volta devagar, ou quicaria a cada passo.
- **Só o salto do chão é espalhado no tempo.** O que muda porque o pé andou na ladeira, ou porque o elevador subiu, vale na hora.
- **Parado:** 150 lugares e direções sorteados em cada um de cinco chãos (rampas de 20, 30 e 40 graus, escada e morro). A sola
  não entra nem flutua mais de 2 cm.
- **Andando,** medido com o andar do boneco: nas rampas e no morro o pé plantado não erra mais de 2 a 3 cm. Descendo a escada
  sem parar, em 5% do tempo o pé pousa com folga, enquanto o degrau é acompanhado.
- **No plano nada muda.** Custa perto de 1 microssegundo por corpo com uma dúzia de caixas.
- **Onze defeitos plantados,** e os testes pegam os onze.
- Um pé meio para fora do degrau se apoia na quina, com o resto no ar. É o que a pose permite sem mudar o pé de lugar.
