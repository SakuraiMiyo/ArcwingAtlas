PRAGMA foreign_keys = ON;
PRAGMA user_version = 1;
CREATE TABLE airport(
  iata TEXT PRIMARY KEY CHECK(length(iata)=3),
  icao TEXT NOT NULL, name TEXT NOT NULL, city TEXT NOT NULL, country TEXT NOT NULL,
  lat REAL NOT NULL CHECK(lat BETWEEN -90 AND 90),
  lon REAL NOT NULL CHECK(lon BETWEEN -180 AND 180),
  category TEXT NOT NULL, scheduled INTEGER NOT NULL CHECK(scheduled IN (0,1)),
  label TEXT NOT NULL
) WITHOUT ROWID;
CREATE INDEX airport_icao ON airport(icao);
CREATE INDEX airport_country ON airport(country,city);
CREATE TABLE leg(
  network TEXT NOT NULL CHECK(network IN ('world','hefei')),
  id TEXT NOT NULL, origin TEXT NOT NULL REFERENCES airport(iata),
  destination TEXT NOT NULL REFERENCES airport(iata),
  km INTEGER NOT NULL CHECK(km>0), minutes INTEGER NOT NULL CHECK(minutes>0),
  PRIMARY KEY(network,id), CHECK(origin<>destination)
) WITHOUT ROWID;
CREATE INDEX departures ON leg(network,origin,destination);
CREATE INDEX arrivals ON leg(network,destination);
