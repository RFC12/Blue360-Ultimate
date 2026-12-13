#ifndef BLUE360_REPO_H
#define BLUE360_REPO_H

/*
 * Unico lugar donde se define de donde salen las actualizaciones de Blue360 (y un fork solo cambia esto).
 * Debe coincidir con el repositorio donde tools/release.py publica los Releases.
 */
#define BLUE360_GH_OWNER_REPO "sebastian09781/Blue360"
#define BLUE360_GH_RELEASES   "/" BLUE360_GH_OWNER_REPO "/releases"

/* Release "rodante" (pre-release) que tools/release.py actualiza en cada beta: solo lleva update2.txt/.sig.
 * Los .xex de la beta se descargan de su propio tag vX.Y.Z como en el canal estable. */
#define BLUE360_BETA_TAG      "canal-beta"

/* Servidor de reportes de diagnostico (server/report-worker). Vacio = "Enviar reporte" desactivado.
 * Un fork debe poner aqui SU servidor (o dejarlo vacio), no el de este repositorio. */
#define BLUE360_REPORT_HOST   "blue360-reports.sebastiancloud.workers.dev"

#endif /* BLUE360_REPO_H */
