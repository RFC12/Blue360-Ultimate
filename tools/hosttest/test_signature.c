/* Verifica update.txt/update2.txt + .sig con BearSSL, igual que manager/updater.c en la consola
 * (ECDSA P-256 sobre SHA-256, firma r||s de 64 bytes, clave de manager/update_pubkey.h).
 *   test_signature <archivo.txt> <archivo.sig>   -> exit 0 si la firma es valida */
#include <stdio.h>
#include <string.h>
#include "bearssl.h"
#include "update_pubkey.h"

static long slurp(const char* path, unsigned char* buf, long cap) {
    FILE* fp = fopen(path, "rb");
    long n;
    if (fp == NULL) return -1;
    n = (long)fread(buf, 1, (size_t)cap, fp);
    fclose(fp);
    return n;
}

int main(int argc, char** argv) {
    static unsigned char data[65536], sig[256];
    unsigned char hash[32];
    br_sha256_context h;
    br_ec_public_key pk;
    long n, s;
    int ok, flipped;
    if (argc < 3) { fprintf(stderr, "uso: %s manifiesto.txt manifiesto.sig\n", argv[0]); return 2; }
    n = slurp(argv[1], data, sizeof(data));
    s = slurp(argv[2], sig, sizeof(sig));
    if (n < 0 || s != 64) { printf("FALLO: no se pudo leer o la firma no mide 64 bytes\n"); return 1; }
    pk.curve = BR_EC_secp256r1; pk.q = (unsigned char*)g_updPubKey; pk.qlen = sizeof(g_updPubKey);
    br_sha256_init(&h); br_sha256_update(&h, data, (size_t)n); br_sha256_out(&h, hash);
    ok = br_ecdsa_i31_vrfy_raw(&br_ec_p256_m31, hash, 32, &pk, sig, 64) == 1;
    /* control negativo: un solo bit cambiado debe invalidarla */
    data[0] ^= 1u;
    br_sha256_init(&h); br_sha256_update(&h, data, (size_t)n); br_sha256_out(&h, hash);
    flipped = br_ecdsa_i31_vrfy_raw(&br_ec_p256_m31, hash, 32, &pk, sig, 64) == 1;
    printf("%s: firma %s, manipulado %s\n", argv[1], ok ? "VALIDA" : "INVALIDA", flipped ? "ACEPTADO (MAL)" : "rechazado");
    return (ok && !flipped) ? 0 : 1;
}
