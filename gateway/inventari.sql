-- P4 · Exercici 5 · Inventari de dispositius a PostgreSQL
-- S'executa com a usuari postgres:  sudo -u postgres psql -f inventari.sql
-- Les contrasenyes reals NO van al repositori: canvieu 'posa-la-teva'.

-- 1. Base de dades de l'inventari
CREATE DATABASE inventari;
\c inventari

-- 2. Taula: un dispositiu per fila.
--    device_id és el mateix identificador que el tag d'InfluxDB (node01, node02...).
--    La clau primària no deixa repetir un device_id i els CHECK no deixen textos buits.
CREATE TABLE dispositius (
    device_id TEXT PRIMARY KEY CHECK (device_id <> ''),
    ubicacio  TEXT NOT NULL CHECK (ubicacio <> '')
);

-- 3. Ningú es pot connectar a la base de dades si no se li dona permís
REVOKE CONNECT ON DATABASE inventari FROM PUBLIC;

-- 4. Rol de Node-RED: només pot llegir, afegir, canviar i esborrar files de dispositius
CREATE ROLE nodered LOGIN PASSWORD 'posa-la-teva';
GRANT CONNECT ON DATABASE inventari TO nodered;
GRANT SELECT, INSERT, UPDATE, DELETE ON dispositius TO nodered;

-- 5. Rol de Grafana: només pot llegir
CREATE ROLE grafana LOGIN PASSWORD 'posa-la-teva';
GRANT CONNECT ON DATABASE inventari TO grafana;
GRANT SELECT ON dispositius TO grafana;
