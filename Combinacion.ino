#include <Arduino.h>

// ==========================================
// CONFIGURACION GENERAL
// ==========================================

const int POP_SIZE = 8;
const int TOTAL_HIJOS = 16;
const int NUM_ELITE = 4;

const int PROGRAMADOR = 0;
const int VELOCISTA = 1;
const int NUM_FUNCIONES = 2;

const int BITS_PROGRAMADOR = 9;
const int BITS_VELOCISTA = 6;

const unsigned int MASCARA_PROGRAMADOR = 511;
const unsigned int MASCARA_VELOCISTA = 63;

struct Individuo {
  unsigned int cromosoma;
  double aptitud;
  double valor;
};

Individuo poblacion[NUM_FUNCIONES][POP_SIZE];
Individuo hijos[NUM_FUNCIONES][TOTAL_HIJOS];

Individuo mejorHistorico[NUM_FUNCIONES];

int generaciones;
double probabilidadMutacion;

// ==========================================
// FUNCION DEL PROGRAMADOR
// f(x) = -x^2 + 88x - 1260
// ==========================================

double funcionProgramador(double x) {

  return -(x * x) + (88.0 * x) - 1260.0;
}

// ==========================================
// FUNCION DEL VELOCISTA
// g(x) = -x^4 + 84x^3 - 2628x^2 + 35336x
// ==========================================

double funcionVelocista(double x) {

  return -(x * x * x * x)
         + 84.0 * (x * x * x)
         - 2628.0 * (x * x)
         + 35336.0 * x;
}

// ==========================================
// DECODIFICAR CROMOSOMA
// ==========================================

double decodificar(int tipo, unsigned int cromosoma) {

  if (tipo == PROGRAMADOR) {

    return cromosoma / 4.0;
  }

  return cromosoma;
}

// ==========================================
// EVALUAR INDIVIDUO
// ==========================================

void evaluarIndividuo(int tipo, Individuo &ind) {

  ind.valor = decodificar(tipo, ind.cromosoma);

  if (tipo == PROGRAMADOR) {

    ind.aptitud = funcionProgramador(ind.valor);

  } else {

    ind.aptitud = funcionVelocista(ind.valor);
  }
}

// ==========================================
// MOSTRAR INDIVIDUO
// ==========================================

void mostrarIndividuo(Individuo ind) {

  Serial.print("X: ");
  Serial.print(ind.valor, 2);

  Serial.print(" | Aptitud: ");
  Serial.println(ind.aptitud, 2);
}

// ==========================================
// GENERAR POBLACION INICIAL
// ==========================================

void generarPoblacion(int tipo) {

  Serial.println();

  if (tipo == PROGRAMADOR) {

    Serial.println("===== POBLACION PROGRAMADOR =====");

  } else {

    Serial.println("===== POBLACION VELOCISTA =====");
  }

  for (int i = 0; i < POP_SIZE; i++) {

    if (tipo == PROGRAMADOR) {

      poblacion[tipo][i].cromosoma =
        random(0, MASCARA_PROGRAMADOR + 1);

    } else {

      poblacion[tipo][i].cromosoma =
        random(0, MASCARA_VELOCISTA + 1);
    }

    evaluarIndividuo(tipo, poblacion[tipo][i]);

    Serial.print("Individuo ");
    Serial.print(i + 1);
    Serial.print(" | ");

    mostrarIndividuo(poblacion[tipo][i]);
  }
}

// ==========================================
// ORDENAR POBLACION DE MAYOR A MENOR
// ==========================================

void ordenarPoblacion(Individuo arreglo[], int cantidad) {

  for (int i = 0; i < cantidad - 1; i++) {

    for (int j = 0; j < cantidad - i - 1; j++) {

      if (arreglo[j].aptitud < arreglo[j + 1].aptitud) {

        Individuo temporal = arreglo[j];

        arreglo[j] = arreglo[j + 1];

        arreglo[j + 1] = temporal;
      }
    }
  }
}

// ==========================================
// CRUZAMIENTO DE UN PUNTO
// ==========================================

void cruzamiento(
  int tipo,
  Individuo padre1,
  Individuo padre2,
  Individuo &hijo1,
  Individuo &hijo2
) {

  int bits;

  unsigned int mascaraBits;

  if (tipo == PROGRAMADOR) {

    bits = BITS_PROGRAMADOR;
    mascaraBits = MASCARA_PROGRAMADOR;

  } else {

    bits = BITS_VELOCISTA;
    mascaraBits = MASCARA_VELOCISTA;
  }

  int punto = random(1, bits);

  unsigned int mascaraCorte =
    ((1U << punto) - 1) << (bits - punto);

  hijo1.cromosoma =
    (padre1.cromosoma & mascaraCorte) |
    (padre2.cromosoma &
    (~mascaraCorte & mascaraBits));

  hijo2.cromosoma =
    (padre2.cromosoma & mascaraCorte) |
    (padre1.cromosoma &
    (~mascaraCorte & mascaraBits));

  evaluarIndividuo(tipo, hijo1);
  evaluarIndividuo(tipo, hijo2);

  Serial.print("Punto de corte: ");
  Serial.println(punto);

  Serial.print("Hijo 1: ");
  mostrarIndividuo(hijo1);

  Serial.print("Hijo 2: ");
  mostrarIndividuo(hijo2);
}

// ==========================================
// MUTACION
// ==========================================

void mutar(int tipo, Individuo &ind) {

  int bits;

  if (tipo == PROGRAMADOR) {

    bits = BITS_PROGRAMADOR;

  } else {

    bits = BITS_VELOCISTA;
  }

  for (int i = 0; i < bits; i++) {

    double aleatorio =
      random(0, 1000000) / 1000000.0;

    if (aleatorio < probabilidadMutacion) {

      ind.cromosoma ^= (1U << i);
    }
  }

  evaluarIndividuo(tipo, ind);
}

// ==========================================
// CREAR DESCENDIENTES
// ==========================================

void crearDescendientes(int tipo) {

  Individuo grupoElite[POP_SIZE];
  Individuo grupoAleatorio[POP_SIZE];

  // Copiar poblacion para ambos metodos

  for (int i = 0; i < POP_SIZE; i++) {

    grupoElite[i] = poblacion[tipo][i];

    grupoAleatorio[i] = poblacion[tipo][i];
  }

  // Ordenar grupo elite

  ordenarPoblacion(grupoElite, POP_SIZE);

  // Mezclar grupo aleatorio

  for (int i = POP_SIZE - 1; i > 0; i--) {

    int j = random(0, i + 1);

    Individuo temporal = grupoAleatorio[i];

    grupoAleatorio[i] = grupoAleatorio[j];

    grupoAleatorio[j] = temporal;
  }

  Serial.println("\n===== CRUZAMIENTO ELITE =====");

  // Cruzamiento elite

  for (int i = 0; i < POP_SIZE; i += 2) {

    Individuo hijo1;
    Individuo hijo2;

    cruzamiento(
      tipo,
      grupoElite[i],
      grupoElite[i + 1],
      hijo1,
      hijo2
    );

    mutar(tipo, hijo1);
    mutar(tipo, hijo2);

    hijos[tipo][i] = hijo1;
    hijos[tipo][i + 1] = hijo2;

    Serial.println("Despues de mutacion:");

    mostrarIndividuo(hijo1);
    mostrarIndividuo(hijo2);
  }

  Serial.println("\n===== CRUZAMIENTO ALEATORIO =====");

  // Cruzamiento aleatorio

  for (int i = 0; i < POP_SIZE; i += 2) {

    Individuo hijo1;
    Individuo hijo2;

    cruzamiento(
      tipo,
      grupoAleatorio[i],
      grupoAleatorio[i + 1],
      hijo1,
      hijo2
    );

    mutar(tipo, hijo1);
    mutar(tipo, hijo2);

    hijos[tipo][POP_SIZE + i] = hijo1;
    hijos[tipo][POP_SIZE + i + 1] = hijo2;

    Serial.println("Despues de mutacion:");

    mostrarIndividuo(hijo1);
    mostrarIndividuo(hijo2);
  }
}

// ==========================================
// ACTUALIZAR MEJOR RESULTADO HISTORICO
// ==========================================

void actualizarMejor(int tipo) {

  for (int i = 0; i < POP_SIZE; i++) {

    if (poblacion[tipo][i].aptitud >
        mejorHistorico[tipo].aptitud) {

      mejorHistorico[tipo] = poblacion[tipo][i];
    }
  }

  for (int i = 0; i < TOTAL_HIJOS; i++) {

    if (hijos[tipo][i].aptitud >
        mejorHistorico[tipo].aptitud) {

      mejorHistorico[tipo] = hijos[tipo][i];
    }
  }
}

// ==========================================
// SELECCION DE SUPERVIVIENTES
// ==========================================

void seleccionarSupervivientes(int tipo) {

  Serial.println("\n===== SELECCION DE SUPERVIVIENTES =====");

  ordenarPoblacion(hijos[tipo], TOTAL_HIJOS);

  Individuo nuevaPoblacion[POP_SIZE];

  bool seleccionado[TOTAL_HIJOS] = {false};

  // Conservar los 4 mejores

  for (int i = 0; i < NUM_ELITE; i++) {

    nuevaPoblacion[i] = hijos[tipo][i];

    seleccionado[i] = true;
  }

  // Seleccionar 4 aleatorios restantes

  for (int i = NUM_ELITE; i < POP_SIZE; i++) {

    int indice;

    do {

      indice = random(NUM_ELITE, TOTAL_HIJOS);

    } while (seleccionado[indice]);

    seleccionado[indice] = true;

    nuevaPoblacion[i] = hijos[tipo][indice];
  }

  // Actualizar poblacion

  for (int i = 0; i < POP_SIZE; i++) {

    poblacion[tipo][i] = nuevaPoblacion[i];
  }

  Serial.println("Nueva poblacion:");

  for (int i = 0; i < POP_SIZE; i++) {

    Serial.print("Individuo ");
    Serial.print(i + 1);
    Serial.print(" | ");

    mostrarIndividuo(poblacion[tipo][i]);
  }
}

// ==========================================
// MOSTRAR MEJORES RESULTADOS
// ==========================================

void mostrarMejoresResultados() {

  Serial.println("\n====================================");
  Serial.println("       MEJORES RESULTADOS");
  Serial.println("====================================");

  Serial.println("\n===== PROGRAMADOR =====");

  mostrarIndividuo(mejorHistorico[PROGRAMADOR]);

  Serial.println("\n===== VELOCISTA =====");

  mostrarIndividuo(mejorHistorico[VELOCISTA]);

  Serial.println("\n====================================");
}

// ==========================================
// SOLICITAR CONFIGURACION
// ==========================================

void solicitarConfiguracion() {

  Serial.println("ALGORITMO GENETICO COMBINADO");

  Serial.println("\nIngrese numero de generaciones:");

  while (Serial.available() == 0) {}

  generaciones = Serial.parseInt();

  while (generaciones < 1) {

    Serial.println("Ingrese un numero mayor a cero:");

    while (Serial.available() == 0) {}

    generaciones = Serial.parseInt();
  }

  Serial.println("\nIngrese porcentaje de mutacion:");

  Serial.println("Ejemplo: 5 para 5%");

  while (Serial.available() == 0) {}

  double porcentaje = Serial.parseFloat();

  while (porcentaje < 0 || porcentaje >= 100) {

    Serial.println("Valor incorrecto. Ingrese entre 0 y menor a 100:");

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

// ==========================================
// CONFIGURACION INICIAL
// ==========================================

void setup() {

  Serial.begin(9600);

  randomSeed(analogRead(A0));

  Serial.setTimeout(30000);

  delay(1000);

  solicitarConfiguracion();

  // Inicializar historicos y descendientes

  for (int tipo = 0; tipo < NUM_FUNCIONES; tipo++) {

    mejorHistorico[tipo].aptitud = -1.0e30;

    for (int i = 0; i < TOTAL_HIJOS; i++) {

      hijos[tipo][i].aptitud = -1.0e30;
    }

    generarPoblacion(tipo);

    actualizarMejor(tipo);
  }

  // ========================================
  // CICLO DE GENERACIONES
  // ========================================

  for (int gen = 1; gen <= generaciones; gen++) {

    Serial.println("\n\n====================================");

    Serial.print("GENERACION ");
    Serial.println(gen);

    Serial.println("====================================");

    // ------------------------------------
    // FUNCION DEL PROGRAMADOR
    // ------------------------------------

    Serial.println("\nOPTIMIZANDO PROGRAMADOR");

    crearDescendientes(PROGRAMADOR);

    actualizarMejor(PROGRAMADOR);

    seleccionarSupervivientes(PROGRAMADOR);

    actualizarMejor(PROGRAMADOR);

    // ------------------------------------
    // FUNCION DEL VELOCISTA
    // ------------------------------------

    Serial.println("\nOPTIMIZANDO VELOCISTA");

    crearDescendientes(VELOCISTA);

    actualizarMejor(VELOCISTA);

    seleccionarSupervivientes(VELOCISTA);

    actualizarMejor(VELOCISTA);

    // ------------------------------------
    // MOSTRAR RESULTADOS
    // ------------------------------------

    mostrarMejoresResultados();
  }

  // ========================================
  // RESULTADOS FINALES
  // ========================================

  Serial.println("\n===== ALGORITMO FINALIZADO =====");

  mostrarMejoresResultados();

  Serial.println("\n===== MAXIMOS TEORICOS =====");

  Serial.println("\nPROGRAMADOR:");
  Serial.println("X = 44");
  Serial.println("Aptitud = 676");

  Serial.println("\nVELOCISTA:");
  Serial.println("X = 14");
  Serial.println("Aptitud = 171696");
}

// ==========================================
// CICLO PRINCIPAL
// ==========================================

void loop() {

}