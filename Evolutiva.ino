#include <Arduino.h>
#include <math.h>

// =============================================
// CONFIGURACION DEL ALGORITMO GENETICO
// =============================================

const int TAM_POBLACION = 8;
const int TOTAL_HIJOS = 16;
const int NUM_BITS = 9;
const int NUM_ELITE = 4;

const unsigned int MASCARA = 511;

struct Individuo {
  unsigned int cromosomaX;
  unsigned int cromosomaY;

  float x;
  float y;
  float aptitud;
};

Individuo poblacion[TAM_POBLACION];
Individuo hijos[TOTAL_HIJOS];

Individuo mejorHistorico;

int generaciones;
float probabilidadMutacion;

// =============================================
// DECODIFICAR CROMOSOMAS
// RANGO DE 0 A 100
// =============================================

float decodificar(unsigned int cromosoma) {

  return (cromosoma * 100.0) / 511.0;
}

// =============================================
// FUNCION DE DESEMPEÑO
//
// D(x,y) = 10e^... + 14e^... +
//          12e^... + 9e^... +
//          2sin(x/8)cos(y/10)
// =============================================

float evaluarFuncion(float x, float y) {

  float termino1 =
    10.0 * exp(
      -((x - 20.0) * (x - 20.0) +
        (y - 30.0) * (y - 30.0)) / 150.0
    );

  float termino2 =
    14.0 * exp(
      -((x - 50.0) * (x - 50.0) +
        (y - 70.0) * (y - 70.0)) / 180.0
    );

  float termino3 =
    12.0 * exp(
      -((x - 80.0) * (x - 80.0) +
        (y - 25.0) * (y - 25.0)) / 120.0
    );

  float termino4 =
    9.0 * exp(
      -((x - 70.0) * (x - 70.0) +
        (y - 85.0) * (y - 85.0)) / 100.0
    );

  float termino5 =
    2.0 * sin(x / 8.0) * cos(y / 10.0);

  return termino1 + termino2 + termino3
         + termino4 + termino5;
}

// =============================================
// EVALUAR INDIVIDUO
// =============================================

void evaluarIndividuo(Individuo &ind) {

  ind.x = decodificar(ind.cromosomaX);

  ind.y = decodificar(ind.cromosomaY);

  ind.aptitud = evaluarFuncion(ind.x, ind.y);
}

// =============================================
// MOSTRAR INDIVIDUO
// =============================================

void mostrarIndividuo(Individuo ind) {

  Serial.print("X: ");
  Serial.print(ind.x, 2);

  Serial.print(" | Y: ");
  Serial.print(ind.y, 2);

  Serial.print(" | Desempeno: ");
  Serial.println(ind.aptitud, 4);
}

// =============================================
// GENERAR POBLACION INICIAL
// =============================================

void generarPoblacionInicial() {

  Serial.println("\n================================");
  Serial.println("       POBLACION INICIAL");
  Serial.println("================================");

  for (int i = 0; i < TAM_POBLACION; i++) {

    poblacion[i].cromosomaX = random(0, 512);

    poblacion[i].cromosomaY = random(0, 512);

    evaluarIndividuo(poblacion[i]);

    Serial.print("Individuo ");
    Serial.print(i + 1);
    Serial.print(" -> ");

    mostrarIndividuo(poblacion[i]);
  }
}

// =============================================
// ORDENAR POBLACION
// MAYOR A MENOR APTITUD
// =============================================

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

// =============================================
// CRUZAMIENTO DE UN PUNTO
// PARA X Y PARA Y
// =============================================

void cruzamiento(
  Individuo padre1,
  Individuo padre2,
  Individuo &hijo1,
  Individuo &hijo2
) {

  int puntoX = random(1, NUM_BITS);
  int puntoY = random(1, NUM_BITS);

  unsigned int mascaraX =
    ((1U << puntoX) - 1) << (NUM_BITS - puntoX);

  unsigned int mascaraY =
    ((1U << puntoY) - 1) << (NUM_BITS - puntoY);

  // Cruzamiento de X

  hijo1.cromosomaX =
    (padre1.cromosomaX & mascaraX) |
    (padre2.cromosomaX & (~mascaraX & MASCARA));

  hijo2.cromosomaX =
    (padre2.cromosomaX & mascaraX) |
    (padre1.cromosomaX & (~mascaraX & MASCARA));

  // Cruzamiento de Y

  hijo1.cromosomaY =
    (padre1.cromosomaY & mascaraY) |
    (padre2.cromosomaY & (~mascaraY & MASCARA));

  hijo2.cromosomaY =
    (padre2.cromosomaY & mascaraY) |
    (padre1.cromosomaY & (~mascaraY & MASCARA));

  evaluarIndividuo(hijo1);
  evaluarIndividuo(hijo2);

  Serial.print("Punto de corte X: ");
  Serial.println(puntoX);

  Serial.print("Punto de corte Y: ");
  Serial.println(puntoY);

  Serial.println("Hijo 1:");
  mostrarIndividuo(hijo1);

  Serial.println("Hijo 2:");
  mostrarIndividuo(hijo2);
}

// =============================================
// MUTACION
// =============================================

void mutar(Individuo &ind) {

  for (int i = 0; i < NUM_BITS; i++) {

    float aleatorio =
      random(0, 1000000) / 1000000.0;

    if (aleatorio < probabilidadMutacion) {

      ind.cromosomaX ^= (1U << i);
    }

    aleatorio =
      random(0, 1000000) / 1000000.0;

    if (aleatorio < probabilidadMutacion) {

      ind.cromosomaY ^= (1U << i);
    }
  }

  evaluarIndividuo(ind);
}

// =============================================
// CRUZAMIENTO DE UN GRUPO
// =============================================

void cruzarGrupo(
  Individuo grupo[],
  int posicionInicial,
  const char nombre[]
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

// =============================================
// CREAR DESCENDIENTES
// =============================================

void crearDescendientes() {

  Individuo grupoElite[TAM_POBLACION];

  Individuo grupoAleatorio[TAM_POBLACION];

  for (int i = 0; i < TAM_POBLACION; i++) {

    grupoElite[i] = poblacion[i];

    grupoAleatorio[i] = poblacion[i];
  }

  // Ordenar grupo elite

  ordenarPoblacion(grupoElite, TAM_POBLACION);

  // Mezclar grupo aleatorio

  for (int i = TAM_POBLACION - 1; i > 0; i--) {

    int j = random(0, i + 1);

    Individuo temporal = grupoAleatorio[i];

    grupoAleatorio[i] = grupoAleatorio[j];

    grupoAleatorio[j] = temporal;
  }

  cruzarGrupo(grupoElite, 0, "ELITE");

  cruzarGrupo(grupoAleatorio, 8, "ALEATORIO");
}

// =============================================
// ACTUALIZAR MEJOR RESULTADO HISTORICO
// =============================================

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

// =============================================
// CALCULAR APTITUD PROMEDIO
// =============================================

float calcularPromedio() {

  float suma = 0.0;

  for (int i = 0; i < TAM_POBLACION; i++) {

    suma += poblacion[i].aptitud;
  }

  return suma / TAM_POBLACION;
}

// =============================================
// SELECCION DE LA SIGUIENTE GENERACION
// =============================================

void seleccionarSupervivientes() {

  ordenarPoblacion(hijos, TOTAL_HIJOS);

  Individuo nuevaPoblacion[TAM_POBLACION];

  bool seleccionado[TOTAL_HIJOS] = {false};

  // Los cuatro mejores

  for (int i = 0; i < NUM_ELITE; i++) {

    nuevaPoblacion[i] = hijos[i];

    seleccionado[i] = true;
  }

  // Cuatro aleatorios de los restantes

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
}

// =============================================
// MOSTRAR RESULTADOS DE LA GENERACION
// =============================================

void mostrarResultadosGeneracion(int gen) {

  ordenarPoblacion(poblacion, TAM_POBLACION);

  Serial.println("\n================================");

  Serial.print("GENERACION ");
  Serial.println(gen);

  Serial.println("================================");

  Serial.print("MEJOR DESEMPENO: ");
  Serial.println(poblacion[0].aptitud, 4);

  Serial.print("PROMEDIO DE APTITUD: ");
  Serial.println(calcularPromedio(), 4);

  Serial.println("MEJOR COMBINACION DE LA GENERACION:");

  mostrarIndividuo(poblacion[0]);

  Serial.println("MEJOR RESULTADO HISTORICO:");

  mostrarIndividuo(mejorHistorico);
}

// =============================================
// SOLICITAR CONFIGURACION
// =============================================

void solicitarConfiguracion() {

  Serial.println("================================");
  Serial.println(" OPTIMIZACION DE MANUFACTURA");
  Serial.println("================================");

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

// =============================================
// MOSTRAR RESULTADO FINAL
// =============================================

void mostrarResultadoFinal() {

  Serial.println("\n\n================================");
  Serial.println("       RESULTADO FINAL");
  Serial.println("================================");

  Serial.println("\nMEJOR COMBINACION ENCONTRADA:");

  Serial.print("Utilizacion de impresoras (X): ");
  Serial.print(mejorHistorico.x, 2);
  Serial.println("%");

  Serial.print("Capacitacion tecnica (Y): ");
  Serial.print(mejorHistorico.y, 2);
  Serial.println("%");

  Serial.print("Indice de desempeno: ");
  Serial.println(mejorHistorico.aptitud, 4);

  Serial.println("\nREFERENCIA DE LA GRAFICA:");

  Serial.println("X aproximada: 51.25");
  Serial.println("Y aproximada: 70.00");
  Serial.println("Desempeno aproximado: 14.0923");

  Serial.println("\n================================");
  Serial.println("OPTIMIZACION COMPLETADA");
  Serial.println("================================");
}

// =============================================
// SETUP
// =============================================

void setup() {

  Serial.begin(9600);

  randomSeed(analogRead(A0));

  Serial.setTimeout(30000);

  delay(1000);

  solicitarConfiguracion();

  generarPoblacionInicial();

  mejorHistorico.aptitud = -1000000000.0;

  actualizarMejor();

  // Ciclo de generaciones

  for (int gen = 1; gen <= generaciones; gen++) {

    crearDescendientes();

    actualizarMejor();

    seleccionarSupervivientes();

    actualizarMejor();

    mostrarResultadosGeneracion(gen);
  }

  mostrarResultadoFinal();
}

// =============================================
// LOOP
// =============================================

void loop() {

}