# Dataplane Router

Am implementat un router care poate sa proceseze pachete IP și ARP, să facă forwarding, să trimită mesaje ICMP și să gestioneze tabela ARP. Proiectul este structurat pe mai multe module:

-   `router.c` - conține logica principală a router-ului
-   `arp.c` - conține implementarea protocolului ARP
-   `icmp.c` - conține implementarea mesajelor ICMP
-   `trie.c` - conține implementarea structurii trie pentru căutarea eficientă în tabela de rutare

## Task 1 - Procesul de dirijare

Pentru acest task am implementat procesul de forwarding pentru pachetele IP. Am pornit de la implementarea din laboratorul 4, pe care am modificat-o pentru a se potrivi cerințelor temei.

Funcția principală care se ocupă de această parte este `process_ipv4_packet` din `router.c`. În această parte verific validitatea pachetelor, decrementez TTL-ul, recalculez checksum-ul și rescriu adresele MAC pentru forwarding. Folosesc funcția `should_process_packet` pentru a verifica dacă un pachet trebuie procesat sau nu.

## Task 2 - Longest Prefix Match eficient

Pentru LPM am implementat o structură de date trie, care este mult mai eficientă decât căutarea liniară. În loc să parcurg toată tabela de rutare pentru fiecare pachet, folosesc un trie care îmi permite să găsesc cel mai bun prefix în timp logaritmic.

Implementarea se găsește în `trie.c` și constă în:

-   `init_trie` - creează trie-ul
-   `insert_route` - adaugă rutele în trie
-   `get_best_route_trie` - găsește cele mai bune rute pentru un IP destinație

Fiecare nod din structura trie poate avea doi copii (0 și 1) corespunzători biților din adresa IP. La căutare, parcurg trie-ul urmărind biții adresei destinație și returnez cea mai specifică rută găsită.

## Task 3 - Protocolul ARP

Pentru protocolul ARP, am implementat logica în `arp.c`. Principalele funcționalități sunt:

-   `init_arp` - creează și inițializează structura ARP
-   `get_arp_entry` - caută o intrare în tabela ARP după IP
-   `add_arp_entry` - adaugă o intrare nouă în tabela ARP
-   `send_arp_request` - trimite cereri ARP
-   `send_arp_reply` - trimite răspunsuri ARP
-   `process_arp_packet` - procesează pachetele ARP primite
-   `queue_packet` - pune pachetele în coadă când așteptăm răspuns ARP
-   `process_queued_packets` - procesează pachetele din coadă după primirea unui răspuns ARP

Rețin adresele MAC asociate cu adresele IP într-un cache. Când nu știu adresa MAC pentru un next hop, trimit un ARP request și pun pachetul în așteptare. Când primesc răspunsul, procesez toate pachetele care așteptau pentru acea adresă.

## Task 4 - Protocolul ICMP

Pentru ICMP, am implementat suportul pentru următoarele tipuri de mesaje:

-   Echo Reply (răspuns la ping)
-   Time Exceeded (când TTL expiră)
-   Destination Unreachable (când nu există o rută)

Funcțiile relevante din `icmp.c` sunt:

-   `send_icmp` - funcție generică pentru trimiterea de mesaje ICMP
-   `send_icmp_echo_reply` - răspunde la cereri ping
-   `send_icmp_time_exceeded` - trimite mesaj când TTL ajunge la 0
-   `send_icmp_dest_unreachable` - trimite mesaj când nu există rută

Pentru mesajele de eroare, adaug în pachet headerul IP original și primii bytes din pachetul care a generat eroarea. La ping-uri, copiez datele din cerere în răspuns și schimb tipul pachetului.
