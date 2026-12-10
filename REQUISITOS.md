# **Documento de Projeto Automatização de Projetores** 

### Escola Senai Paulo Antônio Skaf 

Eduardo dos Santos Babetto Rafael Ribeiro gonçalves Jean Sá de Oliveira Diogo Aguera Steinle Nicolas Chagas Pereira 

Documento de Projeto – Automação de projetores 

São Paulo – 2026 

### Sumário 

1. Histórico de revisões do Documento 

2. Introdução 

   - 2.0 Propósito do Documento de Projeto de Software 

   - 2.1 Público-Alvo 

3. Descrição Geral do Produto 

   - 3.1 Situação Problema 

   - 3.2 Situação Atual 

   - 3.3 Proto Persona 

   - 3.4 Mapa de Empatia 

   - 3.5 Proto Jornada 

   - 3.6 Solução Desenvolvida 

   - 3.7 Tecnologias Utilizadas 

   - 3.8 Atores 

      - 3.8.1 Usuário X 

4. Requisitos 

   - 4.0 Regras de Negócio 

   - 4.1 Requisitos Funcionais 

   - 4.2 Requisitos Não Funcionais 

5. Fluxograma 

6. Protótipos – TinkerCad 

- 6.1   Histórias de usuários 

1. **Histórico de revisões do Documento** 

|**Versão**|**Data**|**Autor**|**Descrição**|
|---|---|---|---|
|1.0|04/12/2026|Equipe D.K|Preenchimento inicial do documento|
|1.1|07/12/2026|Equipe D.K|Desenvolvimento do projeto no TinkerCad|



## 2. **Introdução** 

### 2.0 Propósito do Documento de Projeto de Software 

Este documento apresenta a visão geral do projeto de automação de projetores, detalhando o objetivo da solução, solicitado pelos professores Thiago e Tadeu. Além disso, aborda os principais desafios técnicos e operacionais do cenário atual e define o escopo do que será implementado para tornar o uso dos equipamentos mais rápido, prático e confiável. 

### 2.1 Público-Alvo 

O público alvo será os alunos e professores do SENAI. 

## 3. **Descrição Geral do Produto** 

### 3.1 Situação Problema 

Atualmente, o desligamento dos projetores depende de ação manual ao fim das atividades, o que frequentemente gera esquecimentos quando a sala fica vazia. Como resultado, os equipamentos permanecem ligados sem uso, aumentando o consumo de energia, acelerando o desgaste da fonte de luz e gerando custos operacionais desnecessários para a equipe e para a instituição. 

### 3.2 Situação Atual 

Hoje, a operação e o desligamento dos projetores são realizados manualmente pelos usuários ou pela equipe de apoio ao final das atividades. Como não há detecção automática de ocupação nem temporizador inteligente integrado ao ambiente, o controle depende da atenção das pessoas na rotina diária, o que leva a falhas recorrentes quando a 

sala é liberada mais cedo ou às pressas. 

### 3.3 Proto Persona 

##### Proto persona 



<!-- Start of picture text -->
Registros da Persona.<br>Comportamentos Necessidades<br>Hábitos, rotina, canais que usa O que precisa para atingir seus objetivos<br>Confere o Whatssap e o e-mail logo cedo Um lugar único para arrumar os Projetores<br>Liga todos os projetores da sala Uma maneira de facilitar e diminuir o tempo<br>Começa a dar aula para as turmas perdido ajeitando os projetores<br>Thiago Augusto Oliveria<br>Objetivos Dores<br>O que quer alcançar Frustrações e obstáculos<br>Perfil<br>Entregar as matérias das aulas Perca de tempo das aulas ajeitando e esperando<br>Idade, profissão, local, contexto Aplicar os projetos para as turmas os Projetores.<br>37 anos, Professor de T.I Arrumar mais rápido os projetores<br>São Paulo, SP<br>Namorando<br>Trabalho integral, de manha, tarde e noite<br>dando aulas em turmas diferentes<br>Objetivo Final<br>O que ainda é suposição e como vamos confirmar<br>Citação Fazer um acesso para configurações dos projetores de forma fácil;<br>Uma frase que resume a persona Diminuir o atraso das aulas;<br>"Preciso ligar tudo quando chego na sala e<br>isso demora demais."<br><!-- End of picture text -->

### 3.4 Mapa de Empatia 

##### Mapa de empatia 



<!-- Start of picture text -->
Mapa de empatia "De navo o<br>Prajetar<br>ficou<br>lgado<br>Adicione sticky notes em cada quadrante com o que você sabe sobre a persona em foco.<br>Pensa e sente vê<br>Preocupações, aspirações, o que importa Ambiente, concorrentes, o que há ao redor<br>Medo deperderprazos estressadoSente-se sempre dernona prhcomaca as 745 masthomura pora ligarnomn o hempo quéos pregrtures éisCetamba, paulaCoirece" imierveio e de vamostrendo a telaaul durarce ficou ligadoAllampata aparelhosa ligar noinicio daMuitosaula Projetoresdemorampara ligar Alunos ficamconversando<br>Thiago<br>Oliveir<br>Ouve a Fala e faz<br>O que amigos, chefes e a mídia dizem Atitudes, comportamentos, o que diz em público<br>calendáriopede paraentregar Colegasindicamatalhos falam que daRedes sociaismais tempopran ner ajeitamentoaparelhosRotina dedos para ligar oscontroleprecisaachar o importantesemails eOlha osavisos<br>no prazo projetores<br>Dores Ganhos<br>Medos, frustrações, obstáculos Desejos, necessidades, medidas de sucesso<br>Demora Falta Conseguirconcluir Conseguirutilizar Passar os<br>Retrabalhoconstante na ligaçãodos de junto com ocalendário tempo detodo o nias datasprojetos<br>projetores tempo escolar aula certas<br><!-- End of picture text -->



<!-- Start of picture text -->
Adicione sticky notes em cada quadrante com o que você sabe sobre a persona em foco.<br><!-- End of picture text -->

### 3.5 Proto Jornada Proto jornada 



<!-- Start of picture text -->
Cenário: Problema:<br>Professor<br>Demora para iniciar a aula por conta dos Queima do LED do projetor e perda de<br>projetores demorarem a ligar e Gasto tempo de aula desnecessária<br>desnecessario com lampadas queimadas<br>Thiago<br>Chegando na sala Coloca os Projetores iniciar para Resmungar sobre a demora Deixar o projetor ligado durante o Voltar para a sala de aula e ver as<br>Ações iniciar a aula intervalo lampadas do projetores<br>aueimadas<br>"Já deu o horario da aula, preciso "Esses projetores demoram muito "Já perdi muito tempo de aula por "Para economizar tempo vou deixar "Eles ficarem nessa tela azul durante<br>Pensamentos abrir a sala e arrumar as coisas para para ligar, preciso dar a minha aula" conta desses projetores" esses projetores ligados, assim na o intervalo deve ter queimado as<br>comecar a explicacao" volta do intervalo nao perco tempo* lamapadas deles"<br>Pensativo Inquieto Raiva Satisfação e alegria Raiva e tristeza<br>Emoções<br>Nenhuma Demora para iniciar os projetores, Tempo de aula já perdido Nenhum Lâmpadas queimadas, causano perca<br>Dores caua e oa  cud eula de tempo e de dinheiro<br>Iniciar a aula no horário correto Os projetores já estarem ligados para Os projetores já estarem ligados Deixar o projetor ligado durante o Achar um metodo de ligar as<br>Oportunidades o inicio da aula para o inicio da aula intervalo lampadas antes das aulas, mas sem<br>deixar ligado na tela azul<br><!-- End of picture text -->

### 3.6 Solução Desenvolvida 

A solução desenvolvida consiste em um sistema de automação de projetores baseado em sensor de presença e temporizador de 10 minutos, integrado ao controle do equipamento. Quando a sala fica sem ocupação, o sistema inicia a contagem regressiva de 10 minutos e desliga o projetor automaticamente, eliminando o esquecimento humano, reduzindo o desgaste por uso desnecessário e economizando energia. 

No projeto, essa solução é apresentada com seu funcionamento automatizado, os benefícios para o dia a dia e os critérios de operação da sala, conectando o problema de esquecimento e desgaste ao uso mais prático e confiável do equipamento. 

- 3.7 Tecnologias Utilizadas 

- Sensor de movimento; 

- Projetor; 

- ESP32; 

- AWS; 

- Botão; 

- Led; 

- Tela LCD; 

- MQTT; 

- Site HTML; 

- Git; 

- GitHub; 

- Trello; 

- Windows; 

- Linux; 

- API. 

- 3.8 Atores 

   - 3.8.1 Thiago 

Possui acesso às funcionalidades de... 

- Ligar o projetor; 

- Desligar o projetor; 

- Ligar sensor; 

- Desligar o sensor. 

## 4. **Requisitos** 

### 4.1 Regras de Negócio 

|**ID**|**Nome**|**Descrição**|
|---|---|---|
|RN1|Regra de fidelidade|O projeto não deve ter seu escopo modificado (como<br>tempo de 10 minutos, tipo de sensor ou lógica de<br>desligamento) sem aprovação formal da equipe.|
|RN2|Regra de fidelidade|O sensor não deve ter sua configuração, posição ou<br>comportamento alterado sem registro e validação no<br>projeto.|
|RN3|Regra de fidelidade|A equipe não deve improvisar soluções alternativas que<br>fujam da arquitetura definida no projeto.|
|RN4|Regra de fidelidade|O documento do projeto deve ser seguido como<br>referência principal para evitar desvios até a conclusão<br>da entrega.|



### 4.2 Requisitos Funcionais 

|**ID**|**Nome**|**Autor**|
|---|---|---|
|RF1|O sistema deve permitir que o usuário opere ou ligue o projetor manualmente<br>quando necessário.|Corpo docente<br>escolar|
|RF2|O sistema deve monitorar a presença de pessoas na sala por meio do sensor de<br>presença.<br>i|Corpo docente<br>escolar|
|RF3|O sistema deve desligar o projetor automaticamente após completar 10<br>minutos sem presença.|Corpo docente<br>escolar|
|RF4|O sistema deve iniciar uma contagem regressiva de 10 minutos quando não<br>detectar movimento válido na sala.|Corpo docente<br>escolar|
|RF5|O sistema deve cancelar a contagem regressiva e manter o projetor ligado caso<br>detecte presença antes do término dos 10 minutos.|Corpo docente<br>escolar|
|RF6|O sistema deve exibir uma indicação visual ou sonora de alerta nos últimos 30<br>segundos antes do desligamento automático do projetor.|Corpo docente<br>escolar|
|RF7|O sistema deve permitir que o usuário reinicie ou prorrogue manualmente o<br>tempo de contagem regressiva sem precisar desligar e ligar o equipamento.|Corpo docente<br>escolar|
|RF8|O sistema deve permitir a ativação ou desativação do modo de desligamento<br>automático pelo usuário conforme a necessidade da atividade em sala.|Corpo docente<br>escolar|



|**ID**<br>**Nome**<br>**Autor**|
|---|



4.3 Requisitos Não Funcionais 

|RNF 1|O sistema não deve travar o controle manual da sala em caso de falha do<br>sensor.|Corpo docente<br>escolar|
|---|---|---|
|RNF 2|O sensor não deve reiniciar a contagem regressiva por ruídos elétricos,<br>oscilações de sinal ou leituras falsas.|Corpo docente<br>escolar|
|RNF 3|Os comandos enviados pelo projeto deverão ser executados rapidamente.|Corpo docente<br>escolar|
|RNF 4|O sensor não deve ser ativado por movimentação externa em corredores ou<br>áreas vizinhas.|Corpo docente<br>escolar|
|RNF 5|O sistema deve preservar o estado de configuração caso ocorra uma queda de<br>energia, retomando a operação normalmente após o restabelecimento<br>elétrico.|Corpo docente<br>escolar|



## 5. **Fluxograma** 



<!-- Start of picture text -->
FLUXOGRAMA Sem implementação - Professores<br>Ligar os<br>Chegar a sala<br>computadores<br>Que maneira<br>Procurar os eu devo ligar<br>o projetor?<br>controles Pegar a escada para<br>ligar no botao<br>Achar e colocar<br>no ângulo para Fim Subir nela e ligar<br>ligar pelo botao<br>corretamente<br>Legenda<br>Início / Fim Etapa Alternativa<br><!-- End of picture text -->

#### FLUXOGRAMA com implementação - Professores 



<!-- Start of picture text -->
Controlar os<br>Início Chegar a sala computadoresLigar os Entrar no WebSitedos projetores projetores ligando-os Fim<br>Legenda<br>Início / Fim Etapa Alternativa<br><!-- End of picture text -->

## 6. **Protótipos – TinkerCad** 



<!-- Start of picture text -->
口<br>8UNO<br>ARDUINO<br>POES ANALOG IN<br><!-- End of picture text -->



### 6.1 Diagrama da arquitetura 



<!-- Start of picture text -->
AlIS Cloud<br>Gestão e Operação<br>Servidar / API<br>(Monitoranento,Estação Linux (Consulta eConandos) (Eventos, Logs eAnazon DynamoDB<br>Scripts e -MQTT / SSH / HTTP Estado)<br>Serviços) AWS IoT Core (Roteanento /Regra IoT<br>MQTT / TLS Filtro)<br>Anbiente / Sala<br>IHM Projetor<br>(Interface Local ESP32 (Desliganento /<br>/ Painel) (Temporizador 10 Controle Manual)<br>nin e Controle)<br>Sensor de<br>Presença<br><!-- End of picture text -->

### 6.2 Histórias de usuários 

##### **1. Desligamento automático após 10 minutos sem presença** 

Como professor em rotina de aula, quero que o projetor desligue automaticamente após 10 minutos sem presença na sala, para evitar desperdício de energia e desgaste desnecessário do equipamento quando eu sair às pressas. 

###### **Critérios de aceitação:** 

- Dado que o projetor está ligado e o sensor de presença não detecta movimento válido na sala, quando completarem exatamente 10 minutos contínuos sem detecção, então o sistema deve enviar o comando de desligamento ao projetor. 

- Dado que a contagem regressiva de 10 minutos está em andamento (ex.: aos 6 minutos), quando o sensor detectar movimento válido na área da sala, então o sistema deve cancelar ou zerar o desligamento e manter o projetor ligado. 

- Dado que o sistema acionou o desligamento automático, quando o tempo total de 10 minutos não tiver sido atingido, então o desligamento automático não deve ocorrer. 

##### **2. Manter o projetor ligado durante atividades com pouco movimento** 

Como professor em rotina de aula, quero que o sensor continue detectando minha presença mesmo quando estou parado ou fazendo movimentos leves (como ler ou digitar), para que o projetor não desligue no meio da minha aula. 

###### **Critérios de aceitação:** 

- Dado que o projetor está ligado e há pessoa presente realizando movimentos leves dentro da área de cobertura da sala, quando o período de observação ultrapassar 10 minutos, então o sistema deve registrar presença e não deve iniciar o desligamento. 

- ● Dado que há movimentação ocorrendo apenas fora da sala (como em corredores ou áreas adjacentes), quando não houver presença na área de cobertura da sala por 10 minutos, então o sistema não deve considerar a movimentação externa como presença válida na sala. 

##### **3. Controle manual sem bloqueio pela automação** 

Como professor em rotina de aula, quero poder ligar ou operar o projetor manualmente quando precisar, para não ficar refém da automação ou perder tempo entre uma turma e outra. 

###### **Critérios de aceitação:** 

- Dado que o projetor está desligado (inclusive após um desligamento automático anterior), quando o usuário acionar o controle manual permitido da sala, então o projetor deve iniciar o processo de ligar normalmente. 

- Dado que o sensor de presença apresentar falha ou indisponibilidade, quando o usuário tentar ligar ou desligar o projetor manualmente, então o controle manual deve continuar funcionando sem bloqueio do sistema de automação. 

##### **4. Impedir uso ou alteração por pessoas não autorizadas** 

Como membro da equipe de suporte/gestão do projeto, quero impedir que pessoas não autorizadas alterem a configuração ou o uso do sensor, para preservar a fidelidade ao projeto e evitar falhas ou desligamentos indevidos. 

###### **Critérios de aceitação:** 

- Dado que o sensor ou o painel de configuração possui bloqueio/proteção de acesso, quando uma pessoa não autorizada tentar alterar parâmetros (como tempo de desligamento, sensibilidade ou modo de operação), então a alteração deve ser bloqueada e o estado original do sistema deve ser mantido. 

- Dado que o sensor está instalado na sala, quando houver tentativa de acesso físico indevido ou manipulação não autorizada sem credencial/permissão, então o sistema não deve permitir mudança de configuração pelo usuário comum. 

