# Recep-ie-i-transmisie-Hamming---Proiect-bti-2026
Codare Hamming: transmisie și recepție în terminal (C)

Aplicație CLI în C care rezolvă pas cu pas, ca la seminar, problemele de codare Hamming pentru orice număr de biți de date (nu doar Hamming (7,4)):

Transmisie: dintr-un mesaj M obține vectorul Hamming v care se trimite.
Recepție: dintr-un vector receptat v verifică, corectează eroarea și reconstruiește M.

Cum funcționează:
p = cel mai mic număr cu 2^p ≥ d + p + 1; lungimea vectorului este n = d + p.
Biții de control (c) sunt pe pozițiile puteri de 2 (1, 2, 4, 8…), biții de date (m) pe restul: v = c1 c2 m3 c4 m5 m6 m7 …
Matricea H are p linii și n coloane; coloana j este numărul j scris în binar.
Transmisie: fiecare linie din H·vᵀ = 0 are un singur bit de control; valoarea lui este XOR între biții de date din linie.
Recepție: e = H·vᵀ. Dacă e = 0 nu sunt erori; altfel e, citit ca număr binar, este poziția bitului eronat, care se inversează.

Metoda de lucru: dezvoltare cu un model de AI (Claude)
Cum am lucrat: am scris o primă variantă a codului, iar modelul a verificat-o, a semnalat problemele (conversii gata-făcute, depășiri de buffer, lipsa validării) și a completat ce lipsea. Am compilat și testat pe exemplele din seminar.

Plusuri:
-Verificare rapidă a codului și identificarea unor bug-uri (depășire de buffer, buclă infinită la intrare greșită).
-Explicații la cerere pentru orice linie de cod sau concept (matricea H, vectorul erorii).
-Ajutor la respectarea cerințelor (fără funcții de conversie gata-făcute) și la idei de extindere.

Minusuri:
-Codul trebuie verificat: modelul poate greși, de aceea am testat pe exemplele din seminar.
-Risc de a folosi codul fără să-l înțelegi; de aceea l-am parcurs și îl pot explica.
-Cerințele trebuie formulate precis, altfel rezultatul poate fi prea general sau prea complicat.
