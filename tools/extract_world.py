"""Produce the redistributable text snapshot from the two upstream CSV files."""
import csv
import math
import re
import sys
from pathlib import Path

folder = Path(__file__).resolve().parents[1] / 'data/world'
if __name__ == '__main__':
    airports = {}
    with open(sys.argv[1], encoding='utf-8-sig', newline='') as f:
        for row in csv.DictReader(f):
            code = row['iata_code']
            if row['type'] not in ('large_airport', 'medium_airport', 'small_airport'):
                continue
            if not re.fullmatch('[A-Z]{3}', code):
                continue
            airports[code] = row
    with (folder/'airports.tsv').open('w', encoding='utf8', newline='') as f:
        writer = csv.writer(f, delimiter='\t', lineterminator='\n')
        for code, row in sorted(airports.items()):
            writer.writerow([code, row['icao_code'], row['name'], row['municipality'],
                             row['iso_country'], row['latitude_deg'], row['longitude_deg'],
                             row['type'], int(row['scheduled_service'] == 'yes')])
    pairs = set()
    with open(sys.argv[2], encoding='utf8') as f:
        for r in csv.reader(f):
            a, b = r[2], r[4]
            if a != b and r[7] == '0' and all(airports.get(k, {}).get('scheduled_service') == 'yes'
                                                for k in (a, b)):
                pairs.add((a, b))

    def xyz(code):
        lat, lon = (math.radians(float(airports[code][key])) for key in ('latitude_deg', 'longitude_deg'))
        return math.cos(lat)*math.cos(lon), math.cos(lat)*math.sin(lon), math.sin(lat)

    with (folder/'network.tsv').open('w', encoding='ascii', newline='\n') as f:
        for a, b in sorted(pairs):
            km = max(1, round(12742 * math.asin(min(1, math.dist(xyz(a), xyz(b))/2))))
            f.write(f'{a}{b}\t{a}\t{b}\t{km}\t{round(20+km*60/800)}\n')
