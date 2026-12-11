#!/bin/sh
# make-certs.sh - a private certificate authority for the bench, and a
# certificate for the broker signed by it. 101 Arduino SCADA Projects,
# Project 95. Needs openssl 1.1.1 or later. Run it once, in an empty folder:
#     sh make-certs.sh 192.168.1.20
# giving the address of the PC that runs Mosquitto, as GW-1 will type it.
#   ca.key      the authority's private key. Keep it off the network.
#   ca.crt      the authority's certificate. Every client is given this.
#   broker.key  the broker's private key. Stays on the broker.
#   broker.crt  the broker's certificate. The broker shows it to clients.
#   ca.h        ca.crt as a C string, for the project folder of p095.
set -e
ADDR=${1:?give the address of the broker, for example 192.168.1.20}
case "$ADDR" in
  *[!0-9.]*) SAN="DNS:$ADDR" ;;
  *)         SAN="IP:$ADDR" ;;
esac
openssl req -x509 -newkey rsa:2048 -nodes -days 3650 \
  -keyout ca.key -out ca.crt -subj "/O=Pecan Flat Bench/CN=Pecan Flat Bench CA" \
  -addext "basicConstraints=critical,CA:TRUE" \
  -addext "keyUsage=critical,keyCertSign,cRLSign"
openssl req -newkey rsa:2048 -nodes -keyout broker.key -out broker.csr \
  -subj "/O=Pecan Flat Bench/CN=$ADDR"
printf 'subjectAltName=%s\nbasicConstraints=CA:FALSE\nkeyUsage=digitalSignature,keyEncipherment\nextendedKeyUsage=serverAuth\n' "$SAN" > broker.ext
openssl x509 -req -in broker.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
  -days 825 -extfile broker.ext -out broker.crt
rm -f broker.csr broker.ext ca.srl
{
  echo '// ca.h - the certificate of the bench authority. Made by make-certs.sh.'
  echo '// It is not a secret. The key that goes with it is.'
  echo 'const char CA_CERT[] ='
  sed 's/.*/"&\\n"/' ca.crt
  echo ';'
} > ca.h
openssl verify -CAfile ca.crt broker.crt
echo "made ca.key ca.crt broker.key broker.crt ca.h for $ADDR"
