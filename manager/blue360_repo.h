#ifndef BLUE360_REPO_H
#define BLUE360_REPO_H

/*
 * Unico lugar donde se define de donde salen las actualizaciones de Blue360 Ultimate.
 * Debe coincidir con el repositorio donde tools/release.py publica los Releases.
 *
 * Repositorio original (creditos): https://github.com/sebastian09781/Blue360
 */
#define BLUE360_GH_OWNER_REPO "RFC12/Blue360-Ultimate"
#define BLUE360_GH_RELEASES   "/" BLUE360_GH_OWNER_REPO "/releases"

/* Release "rodante" (pre-release) que tools/release.py actualiza en cada beta: solo lleva update2.txt/.sig.
 * Los .xex de la beta se descargan de su propio tag vX.Y.Z como en el canal estable. */
#define BLUE360_BETA_TAG      "canal-beta"

/* Servidor de reportes de diagnostico (server/report-worker, Cloudflare Worker).
 * Vacio = funcion desactivada: el Manager dice que no esta configurada y no envia nada.
 * El Blue360 original enviaba a "blue360-reports.sebastiancloud.workers.dev", el servidor personal de su autor;
 * un fork no debe mandar datos de sus usuarios ahi sin su permiso. Despliega el tuyo (server/report-worker,
 * "wrangler deploy") y pon aqui su host, p. ej. "blue360-reports.<tu-cuenta>.workers.dev". */
#define BLUE360_REPORT_HOST   ""

#endif /* BLUE360_REPO_H */
