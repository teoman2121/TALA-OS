/* tala-simge <girdi> <cikti>: resmi TALA ikonuna cevirir (bkz. simge.h) */
#include "simge.h"

int main(int n, char **v) { return n < 3 ? 2 : simge_yaz(v[1], v[2]); }
