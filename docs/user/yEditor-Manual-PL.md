# yEditor — Instrukcja obsługi

Przeglądarka konfliktów między pluginami i kreator łatki scalającej (merged patch) do Morrowinda.

Nazwy menu, przycisków, zakładek i ustawień są podane po angielsku, tak jak wyświetla je program.

## Wczytywanie pluginów

Otwórz menu File i wybierz jeden z trzech sposobów wczytywania:

- **Open Folder** (Ctrl+O) — wskaż folder z plikami ESM/ESP. Pojawi się okno z listą wszystkich znalezionych pluginów. Zaznacz te, które chcesz wczytać. Są posortowane według daty modyfikacji (tak symulowana jest kolejność wczytywania).
- **Open MO2 Profile** — wskaż folder profilu Mod Organizera 2. Program odczytuje pliki loadorder.txt i modlist.txt, aby ustalić, które pluginy wczytać i w jakiej kolejności. Pluginy są wyszukiwane przez wirtualny system plików MO2 (folder overwrite, foldery modów).
- **Open OpenMW Config** — wskaż plik openmw.cfg. Program odczytuje wszystkie wiersze `data=` i `content=`, aby zbudować kolejność wczytywania.

Naraz wczytana jest tylko jedna lokalizacja. Gdy pluginy są już wczytane, a ty otworzysz folder, profil MO2 albo konfigurację OpenMW z innego miejsca, bieżący zestaw jest najpierw zamykany, a na jego miejsce wczytywany jest nowy. Otwarcie drugiej lokalizacji zastępuje poprzednią zamiast wczytywać kilka folderów naraz.

Jeśli istnieje łatka scalająca, zawsze jest wczytywana jako ostatnia, po wszystkich innych pluginach, niezależnie od tego, gdzie MO2 albo OpenMW umieszcza ją w kolejności. Dzięki temu jej kolumna jest zawsze skrajnie po prawej w widoku rekordu i zawsze wygrywa z pluginami, które scala.

Niektórych modów zrobionych dla OpenMW Mod Organizer 2 nie widzi bezpośrednio, więc autor dołącza do nich mały, pusty plugin zastępczy z podwójnym rozszerzeniem, np. plik kończący się na `.omwgame.esp`, `.omwaddon.esp` albo `.omwscripts.esp`. Mod Organizer 2 śledzi plik zastępczy, żeby znać jego miejsce w kolejności wczytywania, a właściwa zawartość leży obok, w pasującym pliku `.omwgame`, `.omwaddon` albo `.omwscripts`. Gdy otwierasz profil Mod Organizera 2, właściwy plik jest teraz automatycznie znajdowany i wczytywany zaraz po pliku zastępczym, więc odczytywane są jego rekordy, a nie pusty zamiennik. Jeśli właściwego pliku nie ma obok pliku zastępczego, w zakładce Log pojawia się ostrzeżenie i wczytywany jest tylko plik zastępczy. Dzieje się tak dla każdego takiego pluginu, niezależnie od ustawienia Show OpenMW Stubs opisanego w części o menu View. To ustawienie decyduje tylko o tym, co pokazuje drzewo.

Okno główne otwiera się od razu, a okno postępu pokazuje, jak daleko zaszło wczytywanie pluginów do pamięci. To samo okno pojawia się przy starcie programu, gdy przywracana jest poprzednia sesja, więc okno główne jest widoczne od razu, zamiast czekać na wczytanie wszystkich pluginów.

Jeśli danych pluginu nie da się poprawnie odczytać, wczytywanie zatrzymuje się w tym miejscu, a błąd pojawia się w zakładce Log. Program nie czyta dalej i nie pokazuje rekordów pod złym typem.

Gdy wczytany plugin wymaga pliku master, którego nie ma wśród wczytanych pluginów, w zakładce Log pojawia się ostrzeżenie z nazwą pluginu i brakującego mastera. Master może po prostu leżeć w innym folderze. Plugin i tak się wczytuje, ale konfliktów z udziałem brakującego mastera nie da się w pełni rozstrzygnąć.

Użyj **Unload All**, aby zamknąć wszystko i zacząć od nowa.

Każda zmiana jest zapisywana na dysk w chwili, gdy ją robisz, więc nie trzeba niczego zapisywać ręcznie. Wczytanie nowego zestawu pluginów, zamknięcie wszystkich, czyszczenie i zamknięcie programu odbywają się od razu, bez pytania o zapis.

## Układ okna

- **Lewa strona** — panel nawigacji z dwiema zakładkami. Zakładka Plugins pokazuje drzewo rekordów ESP/ESM: pluginy na najwyższym poziomie, a pod każdym pluginem rekordy pogrupowane według typu. Zakładka Lua pokazuje rejestracje handlerów Lua OpenMW (funkcji, które mod podpina pod zdarzenie gry), pogrupowane według nazwy moda, w drzewie z dwiema kolumnami. Pierwsza kolumna podaje interfejs i metodę handlera, druga jego argument typu. Drzewo jest na starcie zwinięte i pokazuje tylko nazwy modów. Używa tych samych kolorów konfliktów co zakładka Plugins, a kolor handlera w konflikcie przechodzi w górę na nazwę moda, więc konflikt widać bez rozwijania grupy.
- **Prawa strona** — widok rekordu. Gdy klikniesz rekord w drzewie nawigacji, ten obszar pokazuje wszystkie podrekordy w drzewie z wieloma kolumnami. Każda kolumna to wersja rekordu z jednego pluginu. Skrajnie lewa kolumna to definicja z mastera, kolejne kolumny to nadpisania w kolejności wczytywania.
- **Dół** — zakładka Edit (porównywanie i edycja pól) i zakładka Log (wyniki operacji).

## Drzewo nawigacji

Drzewo używa kolorów, żeby od razu pokazać informacje o konfliktach.

Kolor tła oznacza ogólną wagę konfliktu dla rekordu (najgorszy przypadek spośród wszystkich podrekordów):

- **Zielony** — brak konfliktu. Wszystkie pluginy, które zmieniają ten rekord, zgadzają się co do jego zawartości.
- **Żółty** — nieszkodliwe nadpisanie. Późniejszy plugin zmienia rekord, ale niczego nie psuje (np. lekko przesuwa obiekt).
- **Czerwony** — prawdziwy konflikt. Kilka pluginów wprowadza w tym samym rekordzie zmiany, które się wykluczają.

Kolor tekstu pokazuje, jak konkretna wersja z danego pluginu ma się do pozostałych:

- **Fioletowy** — to definicja z mastera (pierwszy plugin, który definiuje rekord).
- **Szary** — wersja z tego pluginu jest identyczna jak w masterze. Brak faktycznej zmiany.
- **Zielony** — ten plugin nadpisuje mastera i wygrywa (jest wczytany jako ostatni).
- **Pomarańczowy** — ten plugin ma zmianę w konflikcie i wygrywa dzięki kolejności wczytywania.
- **Czerwony** — ten plugin ma zmianę w konflikcie, ale przegrywa (późniejszy plugin ją nadpisuje).

Rekordy bez konfliktu (definiuje je tylko jeden plugin) mają tło bez koloru i czarny tekst.

Różnice w dwóch podrekordach są prawdziwymi konfliktami, ale nie wpływają na kolory, dopóki o to nie poprosisz: liczba obiektów komórki (CELL NAM0) i indeks tekstury terenu (LTEX INTV). Domyślnie rekord, w którym pluginy różnią się tylko jednym z nich, jest pokazany bez konfliktu, dokładnie tak, jakby tej różnicy nie było. Gdy taki podrekord różni się razem z innymi, o kolorze decydują jak zwykle pozostałe podrekordy. Włącz **Show CELL:NAM0 conflicts** albo **Show LTEX:INTV conflicts** w Advanced Filters, żeby pokazać te różnice jak każdy inny konflikt.

Drzewo ma dwie kolumny: ID i Name, czyli identyfikator rekordu i jego nazwę wyświetlaną. Dla zmiennej globalnej kolumna Name pokazuje typ wartości: Short, Long albo Float. W wierszu pluginu przed nazwą pliku w kolumnie ID jest jedna ikona roli. Gdy plugin pasuje do kilku ról, pokazywana jest ta o najwyższym priorytecie, w kolejności: łatka scalająca, kopia z overwrite, typ pliku. Aktywny plugin ma dodatkowo etykietę [Active] po ikonie roli.

- 📜 — plik master, od którego zależą inne pluginy.
- 📄 — zwykły plugin wczytany z folderu moda albo z folderu danych gry.
- ⚙ — łatka scalająca utworzona przez automatyczne scalanie.
- ⚡ — plugin jest wczytany z folderu overwrite MO2. Oznacza to, że istnieje druga (wyczyszczona albo załatana) kopia pliku i jest używana zamiast oryginalnej wersji z moda.
- [Active] — aktywny plugin, czyli ten, do którego trafiają kopiowane rekordy.

Zawartość wyłączona przez użytkownika z łatki scalającej ma przed nazwą znacznik [Excluded], w tym samym miejscu co [Active], więc widać, co automatyczne scalanie pomija. Plugin wyłączony regułą File ma znacznik w drzewie nawigacji oraz w nagłówku swojej kolumny w widoku rekordu, a jego rekordy nie są oznaczane pojedynczo. Reguła Record Type oznacza w drzewie nawigacji każdy rekord tego typu oraz grupę typu rekordu. Reguła Record ID oznacza pasujące rekordy. Reguła Sub-Record oznacza nazwę wiersza podrekordu w widoku rekordu, na przykład „[Excluded] NAM5 - Map Color". Gdy plugin jest jednocześnie aktywny i wyłączony, znaczniki mają postać [Active] [Excluded]. Po najechaniu na znacznik pojawia się powód, na przykład „Excluded by rule file:FGM_MA.esp", oraz lista wszystkich pasujących reguł. Znaczniki podążają za regułami, więc pojawiają się i znikają od razu po dodaniu lub usunięciu reguły w ustawieniach albo z menu kontekstowego. Oznaczane są tylko Twoje reguły. Zawartość, której program sam nigdy nie scala, taka jak skrypty (SCPT), teren (LAND), siatki ścieżek (PGRD) i podrekord CELL NAM0, nie ma znacznika ani podpowiedzi. Znaczniki nie zmieniają kolorów, statusu konfliktu ani tego, które wiersze są widoczne: wyłączona zawartość nadal ma kolor według statusu konfliktu, tak jak wszystko inne.

Gdy drzewo nawigacji ma fokus, możesz przeskoczyć do pluginu, pisząc na klawiaturze. Naciśnij klawisz litery albo cyfry, a zaznaczenie przejdzie do następnego pluginu, którego nazwa pliku zaczyna się od tego znaku. Ponowne naciśnięcie tego samego klawisza przechodzi do kolejnego dopasowania, a po ostatnim wraca do pierwszego pluginu. Wielkość liter nie ma znaczenia i reagują tylko wiersze pluginów, więc klawisze nigdy nie zaznaczają rekordu.

Tytuł okna programu pokazuje aktywny plugin: „yEditor", po nim znacznik [Active] i nazwa pliku aktywnego pluginu.

## Widok rekordu

Kliknięcie rekordu w drzewie nawigacji wyświetla jego pełną zawartość w widoku rekordu. Podrekordy o znanym formacie są rozkładane na czytelne pola (nazwy, pozycje, flagi, statystyki). Nieznane albo binarne podrekordy pokazują tylko liczbę bajtów. Warunek dialogu jest wyświetlany jako zwykłe zdanie, np. „Function Choice == 1", a pod nim jest jego surowy tekst, który można edytować.

Każda kolumna to wersja z jednego pluginu. Nagłówki kolumn pokazują nazwę pliku pluginu w kolorze statusu konfliktu tego pluginu dla danego rekordu. Komórki, w których pluginy mają różne wartości, są podświetlone, żeby konflikty były widoczne.

Pusta komórka oznacza, że plugin nie zawiera tego podrekordu. Zdarza się to, gdy plugin zmienia tylko część pól rekordu.

Wiersz indeksu tekstury terenu jest pokazywany bez kolorów konfliktu, dopóki nie włączysz **Show LTEX:INTV conflicts** w Advanced Filters. Wiersz liczby obiektów komórki w ogóle nie jest pokazywany, dopóki nie włączysz **Show CELL:NAM0 conflicts**. Wtedy pojawia się jako „Object Count" ze zwykłymi kolorami konfliktu. Te dwie opcje zmieniają tylko to, co widać. Nie zmieniają tego, które rekordy trafiają do łatki scalającej ani tego, co ona zapisuje.

Podrekordy są pokazywane w stałej, zawsze tej samej kolejności: najpierw nagłówek rekordu, potem proste pola z jedną wartością (razem z opcjonalnymi wierszami zastępczymi na ich zwykłym miejscu), potem bloki danych, które rozwijają się w kilka wartości, a na końcu powtarzająca się zawartość, np. przedmioty w ekwipunku, czary albo sloty części ciała. Kolejność wynika z jednej wspólnej sekwencji dla wszystkich typów rekordów, więc podrekord występujący w kilku typach, np. nazwa wyświetlana albo ścieżka modelu, zawsze jest w tym samym miejscu względem innych. Kolejność jest taka sama przy każdym otwarciu rekordu, więc pola są zawsze tam, gdzie się ich spodziewasz.

Niektóre pola są połączone w pary, których obie wartości zawsze są scalane razem z tego samego pluginu, nigdy z dwóch różnych. Oba wiersze mają przed nazwą ikonę łącza 🔗, więc widać, że podczas scalania przenoszą się razem. Dotyczy to minimalnych i maksymalnych obrażeń ataku stwora, zakresów obrażeń broni dla cięcia, rąbania i pchnięcia oraz minimalnej i maksymalnej siły efektów zaklęć, czarów, mikstur i składników.

## Odpowiedzi dialogowe

Gdy zaznaczysz rekord DIAL (temat dialogu), widok rekordu pokazuje pod podrekordami dodatkową, zwijaną grupę: Dialogue Responses. Rozwiń ją, aby zobaczyć wszystkie rekordy INFO należące do tematu w ich końcowej, scalonej kolejności, ustalonej tym samym algorytmem, którego używa OpenMW. Zwiń ją, aby ukryć listę.

Każdy INFO jest ustawiany według swojego podrekordu PNAM (Previous Info, czyli poprzednia odpowiedź). Gdy plugin dodaje nowy INFO z PNAM wskazującym na istniejący INFO, nowy jest wstawiany zaraz po nim. Gdy plugin definiuje istniejący INFO na nowo z innym PNAM, ten INFO jest przenoszony na nowe miejsce w łańcuchu.

Każdy wiersz ma etykietę z nazwą wyświetlaną INFO (zwykle ID postaci NPC, która mówi), a każda kolumna pluginu pokazuje tekst odpowiedzi z tego pluginu. Zaznaczenie wiersza odpowiedzi pokazuje jej pełny tekst w porównaniu w panelu Edit, więc długie odpowiedzi można przeczytać w całości. Kolumna jest pusta, gdy plugin nie zawiera danego INFO. Gdy dwa albo więcej pluginów definiuje ten sam INFO z różnym tekstem odpowiedzi, wiersz jest podświetlony jako konflikt, tak jak każdy inny różniący się podrekord. Widać więc nie tylko, który plugin dodaje którą odpowiedź i w jakiej kolejności gracz je zobaczy, ale też gdzie pluginy różnią się w treści.

## Menu kontekstowe

Kliknij prawym przyciskiem myszy w widoku rekordu, aby skopiować zawartość do aktywnego pluginu (domyślnie jest nim łatka scalająca; zobacz Wybór aktywnego pluginu):

- **Copy Record to Active Plugin** — kopiuje cały rekord z zaznaczonej kolumny pluginu do aktywnego pluginu.
- **Copy Sub-Record to Active Plugin** — kopiuje jeden podrekord (jeden wiersz) z kolumny pluginu.
- **Copy Field to Active Plugin** — kopiuje jedno rozłożone pole wewnątrz podrekordu z kolumny pluginu.
- **Copy Bit to Active Plugin** — kopiuje jeden bit flagi (wiersz pod polem Flags, np. Female) z kolumny pluginu. Zmienia w aktywnym pluginie tylko ten bit, a pozostałe flagi rekordu zostawia bez zmian.
- **Copy Group to Active Plugin** — kopiuje grupę powiązanych podrekordów (np. wszystkie pola obiektu umieszczonego w komórce).
- **Remove Sub-Record from Active Plugin** / **Remove Group from Active Plugin** — usuwa zawartość z kolumny aktywnego pluginu.
- **Exclude Sub-Record** / **Include Sub-Record** — dodaje albo usuwa regułę, która wyłącza ten typ podrekordu z łatki scalającej. Gdy podrekord jest już wyłączony, opcja nazywa się „Include Sub-Record" i usuwa regułę. Gdy wyłączony jest cały typ rekordu, opcja jest wyszarzona, bo podrekord jest już objęty wyłączeniem. Reguła trafia na listę wyłączeń łatki scalającej i można ją przejrzeć i zmienić w Settings. Wyłączenie działa tylko na podrekordy najwyższego poziomu. Podrekordy zagnieżdżone w obiektach umieszczonych w komórce nigdy nie są wyłączane, więc reguła taka jak `CELL:DATA` dotyczy danych samej komórki i nie rusza umieszczonych w niej obiektów. Ta opcja jest dostępna tylko w wierszach podrekordów najwyższego poziomu.

Gdy kopiujesz komórkę albo umieszczony w niej obiekt, każdy umieszczony obiekt jest wskazywany na plugin, który go umieścił, a ten plugin staje się masterem aktywnego pluginu, jeśli jeszcze nim nie jest. Komórki, w której którykolwiek plugin ma umieszczony obiekt oznaczony ⚠ (zobacz Scalanie komórek w części Tworzenie łatki scalającej), nie da się w ogóle kopiować, bo master tego obiektu nie jest wczytany, jest wczytany po jego pluginie albo ma numer spoza zakresu: kolejność wczytywania jest błędna albo brakuje mastera. Każda opcja kopiowania na takiej komórce jest wyszarzona, a podpowiedź „Cannot copy: ...” podaje powód: dotyczy to całej komórki, pojedynczego umieszczonego obiektu, grupy, podrekordu, pola i bitu. Popraw kolejność wczytywania albo dodaj brakujący master i skopiuj ponownie.

Kliknij prawym przyciskiem myszy węzeł rekordu należący do aktywnego pluginu w drzewie nawigacji, aby zobaczyć opcję **Remove Record from Active Plugin**. Usuwa ona ten rekord z aktywnego pluginu w całości.

Kliknij prawym przyciskiem myszy węzeł rekordu należący do innego wczytanego pluginu, aby zobaczyć opcję **Copy Record to Active Plugin**. Kopiuje ona cały rekord z tego pluginu do aktywnego pluginu. Jest wyszarzona, jeśli nie ma aktywnego pluginu albo rekord już w nim jest. Komórki z umieszczonym obiektem oznaczonym ⚠ w którymkolwiek pluginie nie da się kopiować (opcja jest wyszarzona, a podpowiedź podaje powód).

To samo menu ma opcję **Remove Record from Plugin**. Po potwierdzeniu rekord jest usuwany z tego pluginu, a zmiana od razu trafia na dysk. Tego usunięcia nie da się cofnąć. Opcja jest wyszarzona, gdy zaznaczony wiersz nie jest rekordem, który można usunąć.

Kliknij prawym przyciskiem myszy węzeł pluginu w drzewie nawigacji, aby zobaczyć opcje dla całego pluginu:

- **Exclude from Merged Patch** / **Include in Merged Patch** — wyłączone pluginy są całkowicie pomijane podczas automatycznego scalania. Ich rekordy nie trafią do łatki scalającej, niezależnie od konfliktów.

## Menu View

Menu View zawiera opcje wyświetlania:

- **Toggle Sidebar** — pokazuje albo ukrywa lewy panel nawigacji, dając widokowi rekordu całą szerokość okna.
- **Toggle Bottom Panel** — pokazuje albo ukrywa dolny panel edycji i logu, dając widokowi rekordu więcej miejsca w pionie. Oba przełączniki pamiętają swój stan między sesjami.
- **Sync Scrolling** — synchronizuje przewijanie dwóch paneli porównania w panelu Edit, więc pozostają wyrównane, gdy przewijasz którykolwiek z nich. Ustawienie jest zapamiętywane między sesjami.
- **Show Only One Column Per Plugin** — gdy plugin definiuje ten sam rekord więcej niż raz, łączy te wersje w jedną kolumnę z ostatnią (wygrywającą) wersją z tego pluginu, zamiast pokazywać osobną kolumnę dla każdego wystąpienia.
- **Strike Out Deleted Records** — pokazuje usunięte rekordy i usunięte obiekty w komórkach przekreślonym tekstem, żeby wyraźnie odróżniały się od aktywnej zawartości.
- **Show Optional Fields** — dodaje wiersz dla każdego podrekordu, który rekord może zawierać, ale obecnie nie zawiera, więc widać pola, które można dodać. Te wiersze zastępcze mają białe tło i jasnoszary tekst i są puste w każdej kolumnie pluginu. Pokazywane są w ten sposób tylko podrekordy występujące raz. Powtarzająca się zawartość, np. przedmioty w ekwipunku albo efekty czarów, nie jest pokazywana. Ustawienie jest zapamiętywane między sesjami.
- **Show OpenMW Stubs** — decyduje, czy puste pluginy zastępcze z podwójnym rozszerzeniem (kończące się na `.omwgame.esp`, `.omwaddon.esp` albo `.omwscripts.esp`) są wyświetlane jako wiersze w drzewie nawigacji. Domyślnie jest wyłączone, więc pliki zastępcze są ukryte, a właściwe pliki OpenMW, które zastępują, pozostają widoczne. Włącz je, aby widzieć też pliki zastępcze. Wpływa to tylko na to, co pokazuje drzewo. Właściwe pliki są wczytywane zawsze. Ustawienie jest zapamiętywane między sesjami.

## Wyszukiwanie na pasku narzędzi

Pasek narzędzi ma trzy filtry, które działają razem: rekord jest widoczny tylko wtedy, gdy spełnia naraz warunki wszystkich aktywnych filtrów. Włączenie Conflicts Only, gdy aktywne są już filtr zaawansowany i wyszukiwanie, jeszcze bardziej zawęża drzewo, zamiast zastępować któryś z nich.

**Conflicts Only** to szybki filtr, który ogranicza drzewo nawigacji do rekordów zmienianych przez kilka pluginów, czyli tych z konfliktem albo z nieszkodliwym nadpisaniem. Dotyczy tylko konfliktów i łączy się z aktywnym filtrem zaawansowanym albo wyszukiwaniem.

Pole wyszukiwania na pasku narzędzi filtruje drzewo nawigacji według ID rekordu albo nazwy wyświetlanej. Wpisz zapytanie, przyciskami przełączającymi wybierz pola do przeszukania i naciśnij Enter. Wyszukiwanie łączy się z Conflicts Only i z kryteriami filtra zaawansowanego, które już obowiązują.

- **Aa** — rozróżnianie wielkości liter. Gdy jest wyłączone, wyszukiwanie ignoruje wielkość liter.
- **.\*** — traktuje zapytanie jako wyrażenie regularne.
- **ID** — szuka w wewnętrznym ID rekordu (np. „iron_dagger", „balmora_guild").
- **Name** — szuka w nazwie wyświetlanej rekordu (np. „Iron Dagger", „Balmora Mages Guild").
- **Advanced Filters...** — otwiera okno filtra zaawansowanego. Można w nim filtrować według wagi konfliktu, statusu konfliktu dla każdego pluginu, typu rekordu, stanu usunięcia i kryteriów handlerów Lua. Lista typów rekordów używa tych samych czytelnych nazw co drzewo nawigacji (np. Cell, Creature, Dialogue Response), a nie surowych czteroliterowych kodów. Rekordy konfiguracji Lua OpenMW, które występują w plikach zawartości zrobionych dla OpenMW, są pokazywane jako „Lua Config". Grupa Special ma też opcje Locked Only i Excluded Only. Locked Only ogranicza drzewo do rekordów, które mają w łatce scalającej jakąkolwiek blokadę, czy zablokowany jest cały rekord, czy tylko podrekord, pole, bit albo grupa. Dzięki temu możesz przejrzeć wszystko, czego następne automatyczne scalanie nie ruszy. Excluded Only ogranicza drzewo do rekordów, które twoje reguły wyłączeń trzymają poza scalaniem, dopasowanych według typu rekordu albo ID rekordu. Nie obejmuje podrekordów pominiętych przez regułę wyłączenia podrekordu. Obie opcje są na starcie wyłączone i, jak każde inne kryterium w tym oknie, zawężają wynik razem: włączenie obu pokazuje tylko rekordy, które są naraz zablokowane i wyłączone. Grupa Conflict Display ma dwa osobne pola wyboru, **Show CELL:NAM0 conflicts** i **Show LTEX:INTV conflicts**, oba domyślnie wyłączone. Gdy któreś jest wyłączone, różnica w tym podrekordzie nie sprawia, że rekord jest pokazany jako konflikt w drzewie nawigacji ani w widoku rekordu. Po włączeniu te różnice są pokazywane zwykłymi kolorami konfliktu, a kryteria Conflict All i Conflict This oraz liczniki statusu podążają za tym samym ustawieniem. Zresetowanie filtrów ponownie wyłącza oba pola. Okno otwiera się z wypełnionymi kryteriami zaawansowanymi, które obecnie obowiązują, więc zmiany budujesz na bieżącym wyborze, zamiast zaczynać od zera.
- **No Filters** — przełącznik, który pokazuje, czy jakieś filtry są aktywne. Gdy jest odznaczony (filtry są aktywne), kliknięcie go jednym ruchem czyści Conflicts Only, pole wyszukiwania i filtr zaawansowany, a drzewo nawigacji znów pokazuje wszystkie rekordy. Gdy jest już zaznaczony, kliknięcie nic nie robi.

Naciśnij Escape, aby wyczyścić pole wyszukiwania i usunąć filtr tekstowy.

## Panel Edit

Panel Edit na dole okna ma dwa zadania: porównywanie tekstu i edycję pól.

Gdy klikniesz komórkę w widoku rekordu, panel Edit pokazuje jej wartość po prawej, a po lewej wartość z najbliższej wcześniejszej kolumny pluginu, która faktycznie definiuje to pole. Kolumny z pustym polem są pomijane, więc lewy panel zawsze pokazuje prawdziwą poprzednią wartość do porównania, a nie pustkę. Dokładne znaki, którymi różnią się obie wersje, są podświetlone: znaki, których brakuje w lewej wartości, mają czerwone tło w lewym panelu, a znaki dodane w prawej wartości mają zielone tło w prawym panelu. Podświetlanie działa tak samo, czy prawy panel jest tylko do odczytu, czy do edycji, a podczas wpisywania zmiany znaczniki aktualizują się do nowej wartości.

Przycisk Diff pod porównaniem włącza i wyłącza to podświetlanie. Gdy jest wyłączony, oba panele pokazują zwykły tekst bez kolorów, co przydaje się do czytania surowej zawartości każdej wersji. Przełączenie zachowuje bieżącą pozycję przewinięcia, zamiast wracać na górę.

Edycja pól jest zawsze dostępna w panelu Edit, a zmiany trafiają do kolumny aktywnego pluginu. Edycja pluginu automatycznie go zapisuje, więc zmiany działają od razu po zatwierdzeniu.

Kliknięcie rozłożonego pola w kolumnie aktywnego pluginu włącza panel Edit jako edytor. Prawy panel staje się edytowalny i pojawia się przycisk Apply. Dla pól wyliczeniowych (rasa, klasa, typ) lista rozwijana pokazuje wszystkie dozwolone wartości. Dla pól flag (flagi NPC, flagi komórki) lista rozwijana ma pole wyboru dla każdego bitu flagi. Pola tekstowe, np. nazwy i ID, przyjmują wpisany tekst. Panel sprawdza wpisaną wartość względem ograniczeń pola: zakresu liczbowego, długości tekstu i znaków dostępnych w stronie kodowej. Jeśli wpiszesz znak, którego wybrana strona kodowa tekstu nie potrafi zapisać, pole jest odrzucane z błędem, a znak nie jest po cichu usuwany ani zamieniany, więc przy zapisie nigdy nie tracisz tekstu. Komunikat na lewo od listy wartości i przycisku Apply pokazuje podczas edycji dozwolony zakres pola (np. „Range: 0 to 255" dla pola bajtowego albo „Range: up to 32 bytes" dla nazwy). Jeśli wartość stanie się niepoprawna, pole jest oznaczane na czerwono, a komunikat zmienia się na „Error:" i podaje powód. Pola edytowane listą rozwijaną nie pokazują komunikatu o zakresie, bo lista sama ogranicza wybór. Niektórych pól, które gra sama przelicza, np. Count wpisu na liście poziomowanej, nie można edytować. Zaznaczenie takiego pola pokazuje w tym samym miejscu komunikat „Auto-calculated, not editable", a pole zostaje tylko do odczytu. Pole ID rekordu też jest tylko do odczytu, bo identyfikuje rekord, a zmiana nazwy w miejscu zepsułaby odwołania. Zaznaczenie go pokazuje „Record ID, not editable". Rekordy terenu (landscape) są w całości tylko do odczytu, bo edytor nie pozwala zmieniać danych terenu. Zaznaczenie dowolnego ich pola pokazuje „Landscape data, not editable". Przycisk Apply jest nieaktywny, dopóki wartość nie jest jednocześnie poprawna i inna niż pierwotna. Kliknięcie Apply zmienia plugin, od razu zapisuje zmianę do pliku i odświeża widok rekordu. Nie ma osobnego kroku zapisu ani znacznika niezapisanych zmian. Tekst wpisany w pole, ale niezatwierdzony, nie jest zapisywany. Zapisywane są tylko zmiany zatwierdzone przyciskiem Apply.

## Historia

Zakładka History jest obok zakładek Edit i Log na dole okna. Pokazuje zmiany zrobione w bieżącej sesji, od najnowszej: każdą zatwierdzoną edycję pola i każdy rekord usunięty z pluginu. Każdy wiersz podaje czas zmiany, plugin, którego dotyczyła, i krótki opis zmiany.

Historia dotyczy tylko bieżącej sesji. Nie jest zapisywana na dysk, nie jest przywracana przy następnym uruchomieniu programu i jest czyszczona, gdy zamkniesz wszystkie pluginy. Służy do przeglądania ostatnich zmian i nie pozwala ich cofać.

## Tworzenie łatki scalającej

Kliknij **Create Merged Patch** na pasku narzędzi, aby uruchomić automatyczne scalanie. Scalanie używa bieżącego stanu każdego pluginu, który zawsze jest już zapisany na dysku, więc rusza od razu, bez pytania o zapis.

Automatyczne scalanie wykonuje kilka operacji:

- **Scalanie list poziomowanych** — łączy wpisy ze wszystkich pluginów, które zmieniają poziomowane listy przedmiotów albo stworów. Wpisy dodane przez dowolny plugin są zachowywane, a wpis usunięty przez plugin pozostaje usunięty. Gdy plugin zmienia poziom postaci (PC level) istniejącego wpisu albo to, ile razy przedmiot występuje na liście, ta zmiana jest stosowana, a wygrywa ostatni plugin w kolejności wczytywania. Wpis celowo podany kilka razy, żeby zwiększyć jego szansę, jest zachowywany.
- **Trójstronne scalanie rekordów** — dla rekordów obiektów zmienianych przez kilka pluginów porównuje zmiany każdego pluginu z masterem. Zmiany pól z różnych pluginów, które się nie wykluczają, są łączone w jeden rekord. Pola flag są scalane bit po bicie, więc gdy dwa pluginy przełączają różne flagi w tym samym polu, obie zmiany działają. Dotyczy to też własnych flag rekordu Persistent i Blocked: gdy jeden plugin zmienia flagę, a drugi zostawia ją taką jak w masterze, zmiana jest zachowywana, a obie flagi są scalane niezależnie. Przedmioty w ekwipunku i czary są scalane jak listy: przedmiot albo czar dodany przez dowolny plugin jest zachowywany, a usunięty przez plugin pozostaje usunięty, nawet gdy rekord w masterze nie miał ich wcale. Efekty czaru, zaklęcia lub mikstury nie są łączone: cała lista efektów pochodzi z ostatniego pluginu, który zmienił ją w jakikolwiek sposób (dodanie, usunięcie, zmiana kolejności lub edycja efektu), więc scalony rekord nigdy nie zawiera mieszanki efektów, jakiej nie ma żaden plugin. Warunki odpowiedzi dialogowej działają tak samo: cała lista warunków (razem z wartościami porównania) pochodzi z ostatniego pluginu, który zmienił ją w jakikolwiek sposób, więc warunki z różnych pluginów nie są łączone.
- **Scalanie komórek** — ustawienia komórki (woda, spanie, oświetlenie, region) są scalane według tych samych trójstronnych zasad co inne rekordy. Obiekty umieszczone w komórce są poza tym pozostawione kolejności wczytywania i nie są łączone, z jednym wyjątkiem: gdy dwa pluginy zmieniają właściciela tego samego obiektu (osobę albo frakcję, która się zdenerwuje, gdy go ukradniesz), ta zmiana właściciela trafia do łatki scalającej. Scalany jest w ten sposób tylko właściciel. Pod każdym innym względem obiekt zostaje dokładnie taki, jak zostawił go wygrywający plugin, a obiekty, które plugin tylko dodaje, przesuwa albo na nowo zamyka, nie trafiają do łatki scalającej. Taki obiekt jest zapisywany dla pluginu, który go umieścił, a ten plugin staje się masterem łatki scalającej. Gdy plugin, który umieścił obiekt, jest wyłączony regułą File, zmiana właściciela jest pomijana, a razem z nią przeniesienie tego obiektu do innej komórki, jeśli kopiowana komórka je zawiera. W widoku rekordu wiersz referencji umieszczonego obiektu wygląda jak `Morrowind.esm, master 1, ref 12345`: plugin, który umieścił obiekt, numer mastera zapisany w pluginie z tej kolumny i numer referencji obiektu. Gdy OpenMW nie może użyć numeru mastera, wiersz kończy się ostrzeżeniem, a podpowiedź po najechaniu na komórkę je wyjaśnia: `⚠ master not loaded before this plugin` (wskazany master nie jest wczytany albo jest wczytany po tym pluginie) lub `⚠ invalid master: plugin has 1 master` (numer jest większy niż liczba masterów pluginu). OpenMW traktuje taki obiekt jako nowy obiekt dodany przez ten plugin, więc pokazany plugin to plugin z danej kolumny, a zakładka Log podaje, ile takich obiektów ma każdy plugin. Takie ostrzeżenie oznacza, że kolejność wczytywania jest błędna albo brakuje mastera, więc automatyczne scalanie w ogóle nie scala komórki, w której którykolwiek plugin ma taki obiekt: nic z tej komórki nie trafia do łatki scalającej i zostaje ona kolejności wczytywania, a wszystkie inne rekordy są scalane normalnie. Zakładka Log ma jedno ostrzeżenie na komórkę, z nazwą komórki, pluginem i obiektem.
- **Poprawki błędów** — opcjonalnie poprawia znane błędy silnika: wartości gęstości mgły poza poprawnym zakresem, flagi trwałości przyzwanych stworów i cofanie się nazw komórek.

Każdy rekord scalony z co najmniej trzech pluginów dostaje w zakładce Log jeden wiersz, na przykład `merge 3-way: ARMO "imperial_chain_greaves" (AODT: Patch for Purists.esm; INDX/BNAM: Tribunal.esm)`. Tekst w nawiasie mówi, dlaczego scalony rekord różni się od wygrywającego pluginu, czyli ostatniego w kolejności ładowania pluginu, który ma ten rekord: wymienia podrekordy, których wartość pochodzi z innego pluginu, pogrupowane według tego pluginu, z nazwami podrekordów połączonymi ukośnikiem i pluginami oddzielonymi średnikami w kolejności ładowania. Gdy wszystkie podrekordy pochodzą z wygrywającego pluginu, wiersz kończy się tekstem `(same as winner)`.
Niektóre typy rekordów nigdy nie są zapisywane do łatki scalającej, bo ich zawartości nie da się łączyć pole po polu tak jak obiektów: teren (duże bloki danych terenu), siatki ścieżek (pathgrid) i skrypty. Te typy nadal są widoczne w drzewie nawigacji, więc ich konflikty pozostają widoczne, a pojedynczy rekord z dowolnego pluginu nadal możesz ręcznie skopiować do aktywnego pluginu. Są po prostu pomijane przez automatyczne scalanie i rozstrzyga je kolejność wczytywania.

Scalone odpowiedzi dialogowe zawsze są zapisywane bezpośrednio pod tematem dialogu, do którego należą. Gdy łatka scalająca nie zawiera jeszcze tego tematu, temat jest kopiowany z wygrywającego pluginu, więc każda odpowiedź zostaje w swojej rozmowie.

Okno postępu pokazuje, jak daleko zaszło scalanie podczas przetwarzania rekordów. Po zakończeniu automatycznego scalania łatka scalająca jest zapisywana automatycznie. Miejsce zapisu zależy od sposobu wczytania pluginów: ten sam folder dla Open Folder, folder overwrite MO2 dla Open MO2 Profile albo folder danych OpenMW dla Open OpenMW Config.

Wynik automatycznego scalania możesz poprawić ręcznie. Użyj menu kontekstowego widoku rekordu, aby skopiować pojedyncze podrekordy z dowolnej kolumny pluginu do aktywnego pluginu albo usunąć podrekordy, których nie powinno tam być. Zmiany są zapisywane od razu.

## Wybór aktywnego pluginu

Kopiowanie zawsze trafia do jednego pluginu naraz, zwanego aktywnym pluginem. Jest oznaczony wskaźnikiem ⭐ w drzewie nawigacji i w widoku rekordu, a jego kolumna przyjmuje upuszczane i kopiowane rekordy. Domyślnie aktywnym pluginem jest łatka scalająca, więc jeśli budujesz tylko łatki scalające, nic się dla ciebie nie zmienia. Tytuł okna pokazuje nazwę pliku aktywnego pluginu, więc zawsze widać, który plugin dostanie kopiowane rekordy.

Kliknij **Create New Plugin** na pasku narzędzi, aby utworzyć pusty plugin i ustawić go jako aktywny cel. Program zapyta o nazwę pliku. Plugin startuje bez rekordów i jest zapisywany w tym samym folderze wynikowym co łatka scalająca. Od tej chwili kopiowane rekordy trafiają do nowego pluginu, a nie do łatki scalającej. To wygodny sposób na zrobienie małego pluginu ręcznie, np. poprawki jednego rekordu, bez uruchamiania automatycznego scalania.

Gdy plugin jest zapisywany, czyli gdy tworzysz nowy plugin o istniejącej nazwie albo budujesz łatkę scalającą od nowa, jego data modyfikacji jest ustawiana na bieżącą chwilę. Ponieważ Open Folder ustawia pluginy według daty modyfikacji, świeżo zapisany plik trafia na koniec kolejności wczytywania i wygrywa ze wszystkim, z czego został zbudowany. Tak samo najnowszy plik traktują gra i Mod Organizer 2.

Aby zmienić plugin, który dostaje kopie, kliknij prawym przyciskiem myszy dowolny plugin w drzewie nawigacji i wybierz **Set as Active Plugin**. Opcja jest wyszarzona dla pluginu, który już jest aktywny. Zmiana działa od razu. Zmiany w aktywnym pluginie są już zapisane na dysku, więc nic nie ginie. Aby wrócić do kopiowania do łatki scalającej, ustaw ją znowu jako aktywną.

### Blokowanie wartości w łatce scalającej

Blokowanie dotyczy tylko łatki scalającej, bo blokada chroni wartość przed nadpisaniem przy następnym automatycznym scalaniu. Działa tylko wtedy, gdy łatka scalająca jest aktywnym pluginem. Plugin zrobiony ręcznie przez Create New Plugin nie ma nic, przed czym trzeba by go chronić, więc ta opcja zostaje w menu, ale jest tam wyszarzona.

Kliknij prawym przyciskiem myszy komórkę w kolumnie łatki scalającej i wybierz Lock in Merged Patch, aby zamrozić tę wartość. Możesz zablokować cały rekord, jeden podrekord, rozłożone pole, pojedynczy bit flagi albo grupę. Blokada obejmuje dokładnie to, co kliknąłeś prawym przyciskiem, według tych samych zasad zaznaczania co przy kopiowaniu. Zablokowana komórka ma jasnoniebieskie tło i niebieski tekst i zachowuje wartość z chwili zablokowania. Jeśli później zmienisz zablokowaną wartość, blokada przypina twoją zmienioną wartość: łatka scalająca zachowuje twoją zmianę, a nie wartość z chwili pierwszego zablokowania. Gdy w klikniętej komórce nie ma niczego, co można zablokować, opcja jest wyszarzona. Opcje kopiowania i blokowania zostają w menu prawego przycisku myszy i są wyszarzone, gdy nie mają zastosowania, a po najechaniu na nie podpowiedź podaje powód, na przykład brak aktywnego pluginu, typ rekordu, którego nie można kopiować ani blokować, opcję dostępną tylko w łatce scalającej albo to, że łatka scalająca nie jest aktywnym pluginem. Opcji kopiowania nie ma w menu tylko w kolumnie łatki scalającej, gdy łatka scalająca jest aktywnym pluginem, bo kopiowanie rekordu do niego samego nie ma sensu. W aktywnym pluginie zrobionym ręcznie opcje kopiowania pojedynczego wiersza zostają w menu.

Gdy budujesz łatkę scalającą od nowa, automatyczne scalanie działa jak zwykle, a potem każda zablokowana wartość jest nakładana na wynik, więc scalanie nigdy nie nadpisuje blokady. Przydaje się to, gdy automatyczny wynik dla jednego pola jest zły i chcesz przypiąć wybraną przez siebie wartość, a resztę nadal scalać od nowa. Blokada grupy obejmuje tylko elementy, które były w grupie w chwili blokowania. Jeśli późniejsze scalanie doda do tej grupy nowy element, blokada go nie rusza, a nowy element możesz zablokować osobno, jeśli chcesz.

Cały rekord możesz też zablokować prosto z drzewa nawigacji: kliknij prawym przyciskiem myszy rekord pod łatką scalającą i wybierz Lock in Merged Patch, aby zamrozić cały rekord, albo Unlock in Merged Patch, aby go zwolnić. To najszybszy sposób, żeby przypiąć cały rekord, np. skrypt albo listę poziomowaną. Zablokowany rekord ma w drzewie nawigacji jasnoniebieskie tło i niebieski tekst, więc od razu widać, które rekordy są przypięte.

Kliknij prawym przyciskiem myszy zablokowaną komórkę i wybierz Unlock in Merged Patch, aby usunąć blokadę. Blokady są zapamiętywane między sesjami i przechowywane razem z samą łatką scalającą, więc każda łatka scalająca ma własne blokady. Wczytanie łatki scalającej z innego profilu pokazuje blokady tej łatki, nigdy innej.

Łatkę scalającą można utworzyć nawet przy jednym wczytanym pluginie. Przy jednym pluginie nie ma czego scalać automatycznie, więc łatka startuje pusta. Nadal daje ci kolumnę, do której możesz ręcznie kopiować rekordy, co jest wygodnym sposobem na zbudowanie małej łatki z jednego moda. Pusta łatka jest zapisywana na dysk jak każda inna, a odwołania do masterów dostaje w miarę kopiowania do niej rekordów.

## Plik logu i opcje uruchamiania

Wszystko, co pojawia się w zakładce Log, jest też zapisywane do pliku yEditor.log w folderze tymczasowym (folder, na który wskazuje %TEMP%). Plik zaczyna się od nowa przy każdym uruchomieniu yEditora, a każdy wiersz ma czas zapisu, więc możesz trzymać go otwartego w edytorze tekstu, dołączyć do zgłoszenia błędu albo przeszukać po zamknięciu okna. Trafiają tam też komunikaty z wczytywania i scalania pluginów, których nie ma w zakładce Log.

yEditora można uruchomić z wiersza poleceń z tymi opcjami:

- `--console` wypisuje każdy wiersz logu na bieżąco w wierszu poleceń, z którego uruchomiono yEditora.
- `--debug` dodaje dodatkowe wiersze diagnostyczne oznaczone [debug], które opisują decyzje programu, np. które reguły wyłączeń zostały wczytane, które filtry zastosowano i jaki rodzaj blokady utworzono. Domyślnie są wyłączone i przydają się tylko przy zgłaszaniu albo badaniu problemu.
- `--dump-state <plik.json> [--settings <yEditor.ini>] [--merge] --record TYP:ID [--record TYP:ID ...] (--folder <ścieżka> | --restore-session | <plugin> [<plugin> ...])` zapisuje widok rekordu każdego `--record` do pliku JSON dokładnie tak, jak pokazałoby go okno, i kończy działanie bez otwierania okna. Wykonuje te same kroki co okno: wczytuje yEditor.ini (albo plik podany w `--settings`), wczytuje folder tak jak Open Folder, z zaznaczonymi wszystkimi pluginami (albo podane pluginy w tej kolejności), a z `--merge` uruchamia Create Merged Patch z Twoimi regułami wyłączeń, poprawkami i blokadami. Łatka scalająca, blokady, sesja i ostatni folder nie są zapisywane. Z `--restore-session` zamiast folderu lub pluginów wczytuje pluginy zapisane w sesji pliku ustawień, tak jak okno przy starcie, i zapisuje sesję z powrotem do tego pliku. Dla każdego rekordu plik zawiera nagłówki kolumn i każdy wiersz z etykietą, wartościami dla każdej kolumny i statusem konfliktu, razem ze wszystkimi wierszami zagnieżdżonymi. Blok `context` podaje plik ustawień, wczytane pluginy, reguły wyłączeń, poprawki, plik i liczbę blokad, opcje widoku oraz kroki, które działają inaczej niż w oknie. Kod wyjścia to 0, gdy wszystko zostało zapisane, 1, gdy nie znaleziono pliku ustawień, pluginu albo rekordu, nie utworzono łatki scalającej albo nie udało się zapisać pliku, i 2, gdy opcje są błędne. Przeznaczone do automatycznych sprawdzeń.

## Ustawienia

Otwórz Settings skrótem Ctrl+, albo z menu Tools. Dostępnych jest pięć stron:

- **Appearance** — wybór jasnego albo ciemnego motywu oraz strony kodowej tekstu używanej do wyświetlania tekstu pluginów. Wybierz Windows-1250 dla pluginów polskich i środkowoeuropejskich, Windows-1251 dla rosyjskich, Windows-1252 dla angielskich i innych zachodnich języków albo Windows-1254 dla tureckich. Strona kodowa dotyczy drzewa nawigacji, widoku rekordu i panelu Edit. Zmiana od razu odświeża drzewo nawigacji i widok rekordu. Panel Edit odświeża się przy następnym zaznaczeniu komórki rekordu. Pliki pluginów nie zawierają informacji o kodowaniu, więc wybierz stronę kodową pasującą do języka przeglądanych pluginów. Zła strona kodowa sprawia, że znaki z akcentami i znaki spoza alfabetu angielskiego wyświetlają się jako symbole zastępcze.
- **Output Paths** — ścieżka zapisu łatki scalającej dla każdego sposobu wczytywania (folder, MO2, OpenMW). Zwykle są ustawiane automatycznie i nie trzeba ich zmieniać.
- **Merged Patch** — dwie podzakładki decydują o działaniu automatycznego scalania:
  - **Excludes** — jedna tabela ze wszystkim, co jest wyłączone z łatki scalającej. Każdy wiersz ma rodzaj i cel. Rodzaj decyduje, co reguła dopasowuje: cały plugin File (według nazwy pliku), Record ID (wyrażenie regularne dopasowywane do ID rekordów; ID komórki zewnętrznej to jej pozycja na siatce, zapisywana jako `GRID[x,y]`, więc reguła zbudowana z nazwy komórki nigdy nie pasuje do komórki zewnętrznej), cały Record Type (czteroliterowy kod, np. REGN) albo pojedynczy Sub-Record (w postaci `TYPE:SUB`, np. `CELL:NAM0`). Wybierz rodzaj, wpisz cel i naciśnij Add. Zaznacz wiersz i naciśnij Remove, aby go usunąć. Wyłączenie trzyma dopasowaną zawartość poza łatką scalającą i oznacza ją znacznikiem [Excluded]. Nie zmienia kolorów ani wykrywania konfliktów. Plugin wyłączony jako File nie jest też nigdy wpisany jako master łatki scalającej, więc łatka nie wymaga jego włączenia w kolejności ładowania. Kliknięcie prawym przyciskiem myszy rekordu albo podrekordu w widoku rekordu automatycznie dodaje tu pasującą regułę.
  - **Fixes** — włączanie i wyłączanie poszczególnych poprawek błędów stosowanych podczas scalania: poprawki gęstości mgły, flagi trwałości przyzwanych stworów i ochrony przed cofaniem się nazw komórek.
- **Cleaning** — wybór operacji czyszczenia, które wykonuje przycisk Clean All. Evil GMSTs to pozostałości po Construction Set z Tribunala/Bloodmoona, które mogą powodować problemy w modach niewymagających tych dodatków. Junk cells to puste rekordy komórek zewnętrznych, które zawierają tylko dane pozycji i do niczego nie służą. Grupa Header Repair daje dodatkowe poprawki stosowane podczas czyszczenia: aktualizację rozmiarów plików master w nagłówku pluginu do faktycznych rozmiarów plików na dysku oraz ustawienie pola wersji pluginu na 1.3 (wymagane przez niektóre silniki).

## Czyszczenie pluginów

Kliknij **Clean All** na pasku narzędzi, aby usunąć znane problematyczne rekordy ze wszystkich wczytanych pluginów (poza masterami). Wyczyszczone pluginy są zapisywane w folderze wynikowym obok łatki scalającej. Oryginalne pliki pluginów nigdy nie są zmieniane.

Usuwane są dwa rodzaje rekordów:

- **Evil GMSTs** — ustawienia gry dodawane przez Construction Set podczas edycji pluginów przy wczytanym Tribunalu albo Bloodmoonie. Te ustawienia nadpisują wartości z dodatków i mogą powodować problemy u graczy, którzy dodatków nie mają.
- **Junk cells** — rekordy komórek zewnętrznych, które zawierają tylko podrekordy NAME i DATA, bez obiektów, bez przypisanego regionu i bez żadnej istotnej zawartości. To pozostałości po Construction Set po krótkich edycjach przy granicach komórek.

Przy wczytywaniu przez Open MO2 Profile wyczyszczone pluginy są zapisywane do folderu overwrite MO2. Folder overwrite ma najwyższy priorytet w wirtualnym systemie plików MO2, więc po ponownym wczytaniu tego samego profilu po czyszczeniu automatycznie używane są wyczyszczone kopie zamiast oryginałów. Pluginy wczytane z overwrite mają w drzewie nawigacji ikonę ⚡. Ponowne uruchomienie Clean All na już wyczyszczonym profilu zgłosi „no records to clean", bo wczytane pliki są już wyczyszczonymi wersjami.

## Konflikty handlerów Lua

Po wczytaniu pluginów program przeszukuje te pliki `.omwscripts` w ścieżkach danych, które należą do kolejności wczytywania, w poszukiwaniu rejestracji handlerów Lua OpenMW. Plik `.omwscripts` spoza kolejności wczytywania nie jest przeszukiwany, bo OpenMW również go nie wczytuje. Wykrywa przypadki, w których kilka modów rejestruje handlery na tej samej metodzie interfejsu (np. dwa mody dodają `ItemUsage.addHandlerForType` dla tego samego typu przedmiotu).

Panel nawigacji ma dwie zakładki: **Plugins** (drzewo rekordów ESP/ESM) i **Lua** (rejestracje handlerów). Po zakończeniu skanowania zakładka Lua pokazuje rejestracje pogrupowane według nazwy moda, w drzewie z dwiema kolumnami: pierwsza kolumna podaje interfejs i metodę handlera, druga jego argument typu. Drzewo startuje zwinięte i pokazuje tylko nazwy modów, więc możesz rozwinąć tylko te mody, które chcesz sprawdzić.

Handlery w konflikcie mają te same kolory co konflikty rekordów pluginów, a kolor przechodzi w górę na nazwę moda, więc konflikt widać przed rozwinięciem grupy. Kolory oznaczają:

- **Czerwony** — konflikt blokujący. Jeden handler zwraca false (anuluje akcję), a inny mod oczekuje, że akcja się wykona.
- **Pomarańczowy** — konflikt zmieniający. Kilka handlerów zmienia te same dane w sposób, który może się wykluczać.
- **Zielony** — nakładająca się rejestracja. Kilka modów rejestruje się na tym samym punkcie zaczepienia, ale ich działania są zgodne.

Kliknięcie handlera w konflikcie pokazuje biorące w nim udział mody obok siebie w widoku rekordu. Wyświetlane są dwa wiersze: klasyfikacja handlera (blocking, mutating albo passive) w kolorze wagi konfliktu oraz treść handlera, bez kolorów, żeby kod każdego moda dało się swobodnie przeczytać.
