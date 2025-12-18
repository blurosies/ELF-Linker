Premier démarrage (ou mise à jour de la config)

À faire lors du premier clone, ou si Makefile.am / configure.ac ont été modifiés :

autoreconf --install
./configure && make && make install

En cas d'erreur de configuration

Si vous avez des avertissements ou des erreurs liées à automake/autoconf, nettoyez tout et relancez :

make distclean
autoreconf -vif
autoreconf -vif ./Example_fusion/
refaire ./configure

Utilisation quotidienne

Si vous avez juste modifié du code (.c ou .h), lancez simplement :

make