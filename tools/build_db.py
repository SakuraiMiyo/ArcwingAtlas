"""Build a read-only runtime database from the bundled offline snapshot."""
from pathlib import Path
import csv
import sqlite3
import sys

root = Path(__file__).resolve().parents[1]
data = root/'data'

def rows(file):
    with file.open(encoding='utf8', newline='') as f:
        for r in csv.reader(f, delimiter='\t'):
            if r and not r[0].startswith('#'):
                yield r

def build(target):
    target.parent.mkdir(parents=True, exist_ok=True)
    tmp = target.with_suffix('.sqlite.tmp')
    tmp.unlink(missing_ok=True)
    db = sqlite3.connect(tmp)
    try:
        db.executescript((root/'db/schema.sql').read_text(encoding='utf8'))
        names = dict(rows(data/'world/labels.tsv'))
        with db:
            db.executemany('INSERT INTO airport VALUES(?,?,?,?,?,?,?,?,?,?)',
                           (r+[names.get(r[0],r[2])] for r in rows(data/'world/airports.tsv')))
            for name, file in [('hefei', data/'hefei.tsv'), ('world', data/'world/network.tsv')]:
                db.executemany('INSERT INTO leg VALUES(?,?,?,?,?,?)', ([name]+r for r in rows(file)))
        if list(db.execute('PRAGMA foreign_key_check')) or db.execute('PRAGMA integrity_check').fetchone() != ('ok',):
            raise ValueError('Invalid catalog')
        print('Airports', db.execute('SELECT count(*) FROM airport').fetchone()[0])
        print('Networks', list(db.execute('SELECT network,count(*) FROM leg GROUP BY network')))
        assert db.execute("SELECT icao FROM airport WHERE iata='HFE'").fetchone() == ('ZSOF',)
    finally:
        db.close()
    tmp.replace(target)

if __name__ == '__main__':
    build(Path(sys.argv[1]) if len(sys.argv)>1 else root/'build/flight.sqlite')
