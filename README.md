# IoT-rendszer
IoT rendszer – Felhasználói dokumentáció
1. Bevezetés
Ebben a projektben egy ESP32-alapú IoT rendszert készítettem a Wokwi online szimulátorban. A rendszer DHT22 szenzorral méri a hőmérsékletet és a páratartalmat, az adatokat MQTT-n keresztül elküldi egy publikus brókerre, és 35 °C felett automatikusan bekapcsol egy ventilátort.
A dokumentáció bemutatja, hogyan épül fel a rendszer, hogyan lehet beüzemelni, és hogyan kell használni. Valódi hardver nélkül is kipróbálható, mert minden alkatrész a szimulátorban működik.
 
2. A rendszer áttekintése
Az ESP32 mikrokontroller 5 másodpercenként beolvassa a DHT22 szenzor adatait, megjeleníti őket az OLED kijelzőn, és elküldi MQTT-n. A rendszer ezen kívül parancsokat is fogad, így a LED és a ventilátor távolról is vezérelhető.
A rendszer főbb funkciói:
•	hőmérséklet és páratartalom mérése 5 másodpercenként,
•	az adatok küldése MQTT-n JSON formátumban,
•	a mért értékek kiírása az OLED kijelzőre,
•	a piros LED ki- és bekapcsolása MQTT paranccsal,
•	ventilátor automatikus vezérlése: 35 °C felett bekapcsol, 33 °C alatt kikapcsol,
•	a ventilátor kézi vezérlése MQTT-n (ON, OFF, AUTO).
Az adatok útja: a szenzor az ESP32-nek ad adatot, az ESP32 a Wi-Fi-n át a HiveMQ publikus brókerre küldi, ahonnan egy MQTT kliens (például a HiveMQ webes kliense) olvassa ki. A parancsok ugyanezen az úton, fordított irányban érkeznek vissza az ESP32-hez.
3. Szükséges alkatrészek és eszközök
A projekthez nem kell fizikai hardver, minden alkatrész a Wokwi szimulátorban érhető el.
Alkatrész	Típus a Wokwiban	Szerepe
Mikrokontroller	ESP32 DevKit C V4	A rendszer vezérlője, Wi-Fi kapcsolattal
Szenzor	DHT22	Hőmérséklet és páratartalom mérése
Jelző LED	LED (piros) + 220 Ω ellenállás	Távolról vezérelhető kimenet
Relé	Relay Module	A ventilátor áramkörének kapcsolása
Ventilátor (jelképes)	LED (kék) + 220 Ω ellenállás	A ventilátor működését jelzi, mert a Wokwiban nincs ventilátor alkatrész
Kijelző	SSD1306 OLED, 128×64, I2C	A mért adatok és az állapotok kiírása
Szükséges szoftverek és szolgáltatások:
•	Wokwi (https://wokwi.com), ingyenes fiók elegendő,
•	webböngésző,
•	MQTT kliens, például a HiveMQ webes kliense: https://www.hivemq.com/demos/websocket-client/
Szükséges Arduino könyvtárak: DHT sensor library, Adafruit Unified Sensor, PubSubClient, Adafruit GFX Library, Adafruit SSD1306.
4. Kapcsolási rajz és bekötés
Az alkatrészeket a Wokwi diagram.json fájlja írja le, ezért a bekötés a szimulátorban megnyitáskor automatikusan megjelenik. A bekötés lényege az alábbi táblázatban látható.
Alkatrész	Alkatrész lába	ESP32 láb
DHT22	VCC	3V3
DHT22	SDA (adat)	GPIO 15
DHT22	GND	GND
Piros LED	Anód (+)	220 Ω ellenálláson át GPIO 2
Piros LED	Katód (–)	GND
Relé modul	VCC	5V
Relé modul	GND	GND
Relé modul	IN	GPIO 4
Relé modul	COM	3V3
Relé modul	NO	220 Ω ellenálláson át a kék LED anódjához
Kék LED (ventilátor)	Katód (–)	GND
OLED kijelző	VCC	3V3
OLED kijelző	GND	GND
OLED kijelző	SDA	GPIO 21
OLED kijelző	SCL	GPIO 22
 
 
5. Beüzemelés a Wokwiban
1.	Nyisd meg a https://wokwi.com oldalt, jelentkezz be, majd válaszd a My projects utána New projects és ESP32
2.	A szerkesztő felett lévő füleken (sketch.ino, diagram.json, libraries.txt) cseréld le a fájlok tartalmát a projekt fájljaira. A libraries.txt fület a + gombbal hozhatod létre, ha még nincs.
 
3.	A sketch.ino elején írd át a TOPIC_PREFIX értékét egyedi azonosítóra, mert a publikus brókeren mindenki látja az üzeneteket. Nálam ez Nemeskristof1.
 
4.	Kattints a zöld Start gombra. A soros monitoron megjelenik a Wi-Fi és az MQTT csatlakozás, majd 5 másodpercenként egy JSON üzenet.
 
5.	Ha az alkatrészek nem jelennek meg, vagy a szimuláció panel fekete, a diagram.json fül tartalma hibás. Ilyenkor töröld ki a fül teljes tartalmát (Ctrl+A), és illeszd be újra a fájl tartalmát.
6. A program működése
A program Arduino C++ nyelven készült. Indításkor (setup) inicializálja a szenzort, a kijelzőt és a kimeneteket, csatlakozik a Wokwi-GUEST Wi-Fi hálózatra, majd beállítja az MQTT kapcsolatot. A főciklus (loop) ezután folyamatosan fut.
A főciklus feladatai:
1.	MQTT kapcsolat fenntartása. Ha megszakad a kapcsolat, a program újracsatlakozik, és újra feliratkozik a parancs-topicokra.
2.	Mérés 5 másodpercenként. A program beolvassa a hőmérsékletet és a páratartalmat. Ha a szenzor nem ad értéket, hibaüzenetet ír a soros monitorra.
3.	Ventilátor vezérlése. Automatikus módban 35 °C fölött bekapcsol, 33 °C alatt kikapcsol. A két küszöb közötti 2 °C-os különbség (hiszterézis) megakadályozza, hogy a relé folyamatosan kattogjon a határérték körül.
4.	Kijelző frissítése. Az OLED megmutatja a hőmérsékletet, a páratartalmat, az MQTT kapcsolat állapotát, valamint a ventilátor és a LED állapotát.
5.	Adatküldés. A mért értékek és a ventilátor állapota JSON formában megy ki a <TOPIC_PREFIX>/sensor topicra.
A beérkező MQTT parancsokat külön függvény dolgozza fel: a /led topicra érkező ON/OFF a LED-et, a /fan topicra érkező ON/OFF/AUTO a ventilátor üzemmódját állítja.
 
7. MQTT kommunikáció
Az ESP32 a broker.hivemq.com publikus brókerhez csatlakozik a 1883-as porton. A topicok nevében a saját azonosítóm (Nemeskristof1) szerepel, hogy ne keveredjenek más felhasználók üzeneteivel.
Topic	Irány	Tartalom
Nemeskristof1/sensor	ESP32 → kliens	{"temperature":24.0,"humidity":40.0,"fan":"OFF"}
Nemeskristof1/led	kliens → ESP32	ON vagy OFF
Nemeskristof1/led/state	ESP32 → kliens	A LED aktuális állapota (ON/OFF)
Nemeskristof1/fan	kliens → ESP32	ON, OFF vagy AUTO
Nemeskristof1/fan/state	ESP32 → kliens	A ventilátor aktuális állapota (ON/OFF)
Kipróbálás a HiveMQ webes klienssel:
1.	Nyisd meg a https://www.hivemq.com/demos/websocket-client/ oldalt. A Host broker.hivemq.com, a Port 8884, az SSL be van kapcsolva.
2.	Kattints a Connect gombra. Ha a kapcsolat létrejött, a piros pont zöldre vált.
3.	Az Add New Topic Subscription gombbal iratkozz fel a Nemeskristof1/# topicra. Így minden üzenetet látni fogsz.
4.	A hőmérséklet és páratartalom adatok pár másodpercen belül megjelennek a Messages részben.
 
8. A rendszer használata
Hőmérséklet állítása a szimulációban. Futó szimulációnál kattints a DHT22 szenzorra, és a megjelenő csúszkákkal állítsd a hőmérsékletet és a páratartalmat. Az új érték a következő mérésnél (legfeljebb 5 másodpercen belül) megjelenik a kijelzőn és az MQTT üzenetben.
 
Ventilátor automatikus működése. Állítsd a hőmérsékletet 36 °C-ra: a relé bekattan, a kék LED kigyullad, a kijelzőn a Fan:ON felirat jelenik meg. Ha 32 °C-ra viszed vissza, a ventilátor kikapcsol.
 
LED vezérlése MQTT-ről. A HiveMQ kliens Publish részében add meg a topicot (Nemeskristof1/led) és az üzenetet (ON vagy OFF), majd kattints a Publish gombra. A piros LED ennek megfelelően be- vagy kikapcsol, és a Nemeskristof1/led/state topicon visszajön az állapota.
 
 
 
 
Ventilátor kézi vezérlése. A Nemeskristof1/fan topicra küldött üzenet felülírja az automatikus működést:
•	ON: a ventilátor mindig be van kapcsolva,
•	OFF: a ventilátor mindig ki van kapcsolva,
•	AUTO: visszatér az automatikus, hőmérséklet alapú vezérlése
