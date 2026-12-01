#include <Arduino.h>

// ======================================
// CONFIGURACION DEL ALGORITMO GENETICO
// ======================================

const int TAM_POBLACION = 8;
const int NUM_BITS = 9;
const int TOTAL_HIJOS = 16;
const int NUM_ELITE = 4;
const int NUM_ALEATORIOS = 4;

const unsigned int MASCARA_BITS = 511;

struct Individuo {
  unsigned int cromosoma;
  float valor;
  float aptitud;
};

Individuo poblacion[TAM_POBLACION];
Individuo hijos[TOTAL_HIJOS];

Individuo mejorHistorico;

float probabilidadMutacion;
int generaciones;

// ======================================
// FUNCION OBJETIVO
// f(x) = -x^2 + 88x - 1260
// ======================================

float evaluarFuncion(float x) {
  return -(x * x) + (88.0 * x) - 1260.0;
}

// ======================================
// DECODIFICAR CROMOSOMA
// 7 bits enteros + 2 decimales
// ======================================

float decodificar(unsigned int cromosoma) {

  int parteEntera = cromosoma >> 2;

  int parteDecimal = cromosoma & 3;

  return parteEntera + (parteDecimal / 4.0);
}

// ======================================
// ACTUALIZAR APTITUD
// ======================================

void evaluarIndividuo(Individuo &ind) {

  ind.valor = decodificar(ind.cromosoma);

  ind.aptitud = evaluarFuncion(ind.valor);
}

// ======================================
// MOSTRAR CROMOSOMA
// ======================================

void mostrarCromosoma(unsigned int cromosoma) {

  for (int i = NUM_BITS - 1; i >= 0; i--) {

    Serial.print((cromosoma >> i) & 1);

    if (i == 2) {
      Serial.print(".");
    }
  }
}

// ======================================
// MOSTRAR INDIVIDUO
// ======================================

void mostrarIndividuo(Individuo ind) {

  Serial.print(" Cromosoma: ");

  mostrarCromosoma(ind.cromosoma);

  Serial.print(" | X: ");
  Serial.print(ind.valor, 2);

  Serial.print(" | Aptitud: ");
  Serial.println(ind.aptitud, 2);
}

// ======================================
// GENERAR POBLACION ALEATORIA
// ======================================

void generarPoblacionInicial() {

  Serial.println("\n===== POBLACION INICIAL =====");

  for (int i = 0; i < TAM_POBLACION; i++) {

    poblacion[i].cromosoma = random(0, 512);

    evaluarIndividuo(poblacion[i]);

    Serial.print("Individuo ");
    Serial.print(i + 1);

    mostrarIndividuo(poblacion[i]);
  }
}

// ======================================
// ORDENAR DE MAYOR A MENOR APTITUD
// ======================================

void ordenarPoblacion(
  Individuo arreglo[],
  int cantidad
) {

  for (int i = 0; i < cantidad - 1; i++) {

    for (int j = 0; j < cantidad - i - 1; j++) {

      if (arreglo[j].aptitud <
          arreglo[j + 1].aptitud) {

        Individuo temporal = arreglo[j];

        arreglo[j] = arreglo[j + 1];

        arreglo[j + 1] = temporal;
      }
    }
  }
}

// ======================================
// CRUZAMIENTO DE UN PUNTO
// ======================================

void cruzamiento(
  Individuo padre1,
  Individuo padre2,
  Individuo &hijo1,
  Individuo &hijo2
) {

  int punto = random(1, NUM_BITS);

  unsigned int mascara =
    ((1U << punto) - 1) << (NUM_BITS - punto);

  hijo1.cromosoma =
    (padre1.cromosoma & mascara) |
    (padre2.cromosoma & (~mascara & MASCARA_BITS));

  hijo2.cromosoma =
    (padre2.cromosoma & mascara) |
    (padre1.cromosoma & (~mascara & MASCARA_BITS));

  evaluarIndividuo(hijo1);
  evaluarIndividuo(hijo2);

  Serial.print("Punto de corte: ");
  Serial.println(punto);

  Serial.print("Hijo 1: ");
  mostrarIndividuo(hijo1);

  Serial.print("Hijo 2: ");
  mostrarIndividuo(hijo2);
}

// ======================================
// MUTACION
// ======================================

void mutar(Individuo &ind) {

  for (int i = 0; i < NUM_BITS; i++) {

    float aleatorio =
      random(0, 1000000) / 1000000.0;

    if (aleatorio < probabilidadMutacion) {

      ind.cromosoma ^= (1U << i);
    }
  }

  evaluarIndividuo(ind);
}

// ======================================
// CRUZAR GRUPO DE 8 INDIVIDUOS
// ======================================

void cruzarGrupo(
  Individuo grupo[],
  int posicionInicial,
  String nombre
) {

  Serial.println();
  Serial.print("===== CRUZAMIENTO ");
  Serial.print(nombre);
  Serial.println(" =====");

  for (int i = 0; i < TAM_POBLACION; i += 2) {

    Individuo hijo1;
    Individuo hijo2;

    Serial.println("\nPareja de padres:");

    mostrarIndividuo(grupo[i]);
    mostrarIndividuo(grupo[i + 1]);

    cruzamiento(
      grupo[i],
      grupo[i + 1],
      hijo1,
      hijo2
    );

    mutar(hijo1);
    mutar(hijo2);

    Serial.println("Despues de mutacion:");

    mostrarIndividuo(hijo1);
    mostrarIndividuo(hijo2);

    hijos[posicionInicial + i] = hijo1;

    hijos[posicionInicial + i + 1] = hijo2;
  }
}

// ======================================
// CREAR DESCENDIENTES
// ======================================

void crearDescendientes() {

  Individuo grupoElite[TAM_POBLACION];

  Individuo grupoAleatorio[TAM_POBLACION];

  // Copiar la misma poblacion para ambos metodos

  for (int i = 0; i < TAM_POBLACION; i++) {

    grupoElite[i] = poblacion[i];

    grupoAleatorio[i] = poblacion[i];
  }

  // Cruzamiento elite

  ordenarPoblacion(grupoElite, TAM_POBLACION);

  // Cruzamiento aleatorio: barajar sin reemplazo

  for (int i = TAM_POBLACION - 1; i > 0; i--) {

    int j = random(0, i + 1);

    Individuo temporal = grupoAleatorio[i];

    grupoAleatorio[i] = grupoAleatorio[j];

    grupoAleatorio[j] = temporal;
  }

  cruzarGrupo(grupoElite, 0, "ELITE");

  cruzarGrupo(grupoAleatorio, 8, "ALEATORIO");
}

// ======================================
// SELECCION DE SUPERVIVIENTES
// ======================================

void seleccionarSupervivientes() {

  Serial.println("\n===== SELECCION DE SUPERVIVIENTES =====");

  ordenarPoblacion(hijos, TOTAL_HIJOS);

  Individuo nuevaPoblacion[TAM_POBLACION];

  bool seleccionado[TOTAL_HIJOS] = {false};

  // Conservar los 4 mejores

  for (int i = 0; i < NUM_ELITE; i++) {

    nuevaPoblacion[i] = hijos[i];

    seleccionado[i] = true;
  }

  // Seleccionar 4 aleatorios de los 12 restantes

  for (int i = NUM_ELITE; i < TAM_POBLACION; i++) {

    int indice;

    do {

      indice = random(NUM_ELITE, TOTAL_HIJOS);

    } while (seleccionado[indice]);

    seleccionado[indice] = true;

    nuevaPoblacion[i] = hijos[indice];
  }

  // Actualizar poblacion

  for (int i = 0; i < TAM_POBLACION; i++) {

    poblacion[i] = nuevaPoblacion[i];
  }

  Serial.println("Nueva poblacion:");

  for (int i = 0; i < TAM_POBLACION; i++) {

    Serial.print("Individuo ");
    Serial.print(i + 1);

    mostrarIndividuo(poblacion[i]);
  }
}

// ======================================
// ACTUALIZAR MEJOR RESULTADO HISTORICO
// ======================================

void actualizarMejor() {

  for (int i = 0; i < TAM_POBLACION; i++) {

    if (poblacion[i].aptitud >
        mejorHistorico.aptitud) {

      mejorHistorico = poblacion[i];
    }
  }

  for (int i = 0; i < TOTAL_HIJOS; i++) {

    if (hijos[i].aptitud >
        mejorHistorico.aptitud) {

      mejorHistorico = hijos[i];
    }
  }
}

// ======================================
// MOSTRAR MEJOR RESULTADO
// ======================================

void mostrarMejorResultado() {

  Serial.println("\n===== MEJOR RESULTADO HISTORICO =====");

  mostrarIndividuo(mejorHistorico);
}

// ======================================
// SOLICITAR CONFIGURACION
// ======================================

void solicitarConfiguracion() {

  Serial.println("ALGORITMO GENETICO");
  Serial.println("Funcion: -x^2 + 88x - 1260");

  Serial.println("\nIngrese numero de generaciones:");

  while (Serial.available() == 0) {}

  generaciones = Serial.parseInt();

  if (generaciones < 1) {
    generaciones = 10;
  }

  Serial.println("\nIngrese porcentaje de mutacion (menor a 1):");

  while (Serial.available() == 0) {}

  float porcentaje = Serial.parseFloat();

  while (porcentaje < 0 || porcentaje >= 1) {

    Serial.println("Valor incorrecto. Ingrese un valor entre 0 y menor a 1:");

    while (Serial.available() == 0) {}

    porcentaje = Serial.parseFloat();
  }

  probabilidadMutacion = porcentaje / 100.0;

  Serial.print("\nGeneraciones: ");
  Serial.println(generaciones);

  Serial.print("Mutacion: ");
  Serial.print(porcentaje);
  Serial.println("%");
}

// ======================================
// CONFIGURACION INICIAL
// ======================================

void setup() {

  Serial.begin(9600);

  randomSeed(analogRead(A0));

  Serial.setTimeout(30000);

  delay(1000);

  solicitarConfiguracion();

  generarPoblacionInicial();

  mejorHistorico.aptitud = -1000000000.0;

  actualizarMejor();

  // ==================================
  // CICLO DE GENERACIONES
  // ==================================

  for (int gen = 1; gen <= generaciones; gen++) {

    Serial.println("\n\n================================");

    Serial.print("GENERACION ");
    Serial.println(gen);

    Serial.println("================================");

    crearDescendientes();

    actualizarMejor();

    seleccionarSupervivientes();

    actualizarMejor();

    mostrarMejorResultado();
  }

  Serial.println("\n===== ALGORITMO FINALIZADO =====");

  mostrarMejorResultado();

  Serial.println("\nResultado teorico esperado:");
  Serial.println("X = 44");
  Serial.println("Aptitud = 676");
}

// ======================================
// CICLO PRINCIPAL
// ======================================

void loop() {

}