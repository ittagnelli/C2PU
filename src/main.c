#include "cpu.h"
#include "monitor.h"

// la scheda madre: accende la macchina e apre il pannello di controllo
int main(void)
{
    cpu_reset();        // accensione: segnale di reset
    monitor_avvia();    // il monitor: carica, esegue, mostra
    return 0;
}
