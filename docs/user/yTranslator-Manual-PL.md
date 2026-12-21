# yTranslator — Instrukcja obsługi

Warsztat tłumacza pluginów ESM/ESP do Morrowinda.

Nazwy menu, przycisków, zakładek i statusów są podane po angielsku, tak jak wyświetla je program.

## Pierwsze kroki

Wybierz File → Add Folder i wskaż folder z pluginami i słownikami. Pasek boczny pokaże wszystkie znalezione pliki. Kliknij słownik, aby otworzyć go do edycji. Kliknij plugin prawym przyciskiem myszy, aby uruchomić operacje takie jak Make Dictionary albo Convert Plugin.

## Układ okna

- **Lewa góra** — zakładka Files (pasek boczny z wczytanymi plikami), zakładka Filters (lista typów rekordów), zakładka Statuses (filtr statusów z licznikami) i zakładka Find/Replace (zbiorcze wyszukiwanie i zamiana w tłumaczeniach).
- **Lewy dół** — zakładka Annotations (dopasowania ze słowniczka dla bieżącego wpisu), zakładka Auto Translate (dostawcy tłumaczenia maszynowego) i zakładka History (historia edycji).
- **Prawa góra** — tabela Records ze wszystkimi wpisami aktywnego słownika. Zakładka Preview wyświetla HTML książek dla rekordów TEXT i pełny kod skryptu dla rekordów SCTX/BNAM. Zakładka Log pokazuje wyniki operacji.
- **Prawy dół** — edytor z trzema panelami: Original (tekst źródłowy, tylko do odczytu), Details (informacje o adaptacji, jeśli są dostępne) i Translation (tekst do edycji).
- **Pasek narzędzi** — pole wyszukiwania z przyciskami przełączającymi: Aa dla rozróżniania wielkości liter, .* dla wyrażeń regularnych oraz przyciski kolumn (Key, Original, Translation), którymi wybierasz, w których polach szukać.

## Pasek boczny

Pliki mają kolory zależne od typu: zielony dla pluginów, złoty dla słowników bazowych, niebieski dla słowników użytkownika, fioletowy dla plików lokalizacji YAML. Gwiazdka przed nazwą oznacza niezapisane zmiany.

Kliknij plik lub folder prawym przyciskiem myszy, aby otworzyć jego menu kontekstowe. Pluginy mają Make Dictionary, Make Base Dictionary, Convert Plugin, Convert Plugin with Hyperlinks, Create Patch Plugin i Delete. Słowniki mają Save, Apply Topic Tags, Remove Topic Tags, Generate Localization Files i Delete. Obcojęzyczne pliki YAML mają Make Translation (tworzy plik tłumaczenia na twój język) i Delete. Pliki YAML w twoim języku mają Save i Delete. Pliki lokalizacji (.cel, .mrk, .top) mają Delete. Foldery mają Remove Folder (usuwa folder z paska bocznego) i Delete Folder (usuwa go z dysku).

## Operacje

### Import Archive

File → Import Archive otwiera okno wyboru archiwum zip lub rar. Zawartość jest rozpakowywana do folderu roboczego. W systemie Windows plik 7za.exe musi leżeć w tym samym folderze co program. W systemie Linux polecenie 7z musi być dostępne w PATH (zainstaluj p7zip z menedżera pakietów swojej dystrybucji). Po rozpakowaniu program sam przeszukuje folder roboczy i pokazuje nowe pliki na pasku bocznym.

### Make Dictionary

Kliknij plugin prawym przyciskiem myszy i wybierz Make Dictionary. Program odczytuje z pluginu wszystkie rekordy do tłumaczenia i tworzy nowy plik słownika. Każdy wpis zaczyna ze statusem Untranslated — pola oryginału i tłumaczenia są identyczne.

Wariant „with Base" dodatkowo uzupełnia tłumaczenia z wczytanych słowników bazowych we wpisach, które pasują kluczem albo tekstem oryginału.

### Make Base Dictionary

Kliknij prawym przyciskiem myszy plugin w języku obcym (np. angielski Morrowind.esm) i wybierz Make Base Dictionary. Okno dialogowe poprosi o wskazanie wersji w twoim języku (np. polskiego Morrowind.esm). Program porównuje oba pliki rekord po rekordzie i tworzy z nich pary tłumaczeń.

Dostępne są dwa tryby:

- **Full** — wszystkie dopasowane wpisy dostają status Translated. Gdy tekst oryginalny i tekst w twoim języku są identyczne, wpis jest traktowany jak nazwa własna (to samo słowo w obu językach).
- **Partial** — identyczne wpisy są sprawdzane słownikiem angielskim. Jeśli program wykryje angielskie słowa, wpis dostaje status Untranslated (prawdopodobnie nie został jeszcze przetłumaczony). Jeśli nie wykryje, wpis dostaje status To Verify (prawdopodobnie nazwa własna, ale sprawdź to ręcznie).

### Convert Plugin

Kliknij plugin prawym przyciskiem myszy i wybierz Convert Plugin. Program wstawia do pluginu wszystkie wpisy ze statusem Translated z wczytanych słowników i zapisuje nowy plik wynikowy. Wpisy z każdym innym statusem są pomijane — tekst tych rekordów zostaje taki jak w oryginalnym pluginie.

### Convert Plugin with Hyperlinks

Działa jak Convert Plugin, ale dodatkowo wstawia znaczniki hiperłączy wokół nazw tematów dialogowych w odpowiedziach INFO. Dzięki tym znacznikom gra wyświetla w oknie dialogu klikalne odnośniki do tematów. Użyj tej opcji, gdy przygotowujesz plugin do gry z nawigacją po tematach.

### Create Patch Plugin

Działa jak Convert Plugin, ale plik wynikowy zawiera tylko rekordy, które faktycznie zostały zmienione. Użyj tej opcji, aby przygotować lekką łatkę z tłumaczeniem.

### Dictionary Merger

Tools → Dictionary Merger otwiera okno, w którym wybierasz kilka słowników i ścieżkę pliku wynikowego. Słowniki są łączone według kolejności priorytetu — przy konflikcie wygrywa ostatni słownik na liście.

### Generate Localization Files

Kliknij słownik na pasku bocznym prawym przyciskiem myszy i wybierz Generate Localization Files. Program tworzy trzy pliki w folderze słownika, nazwane tak jak źródłowy ESM:

- **.cel** — przypisuje angielskim nazwom komórek ich tłumaczenia. OpenMW używa go do wyświetlania przetłumaczonych nazw komórek na mapie lokalnej i w komunikatach o zmianie komórki.
- **.mrk** — przypisuje przetłumaczonym nazwom tematów dialogowych ich angielskie odpowiedniki. OpenMW używa go do rozpoznawania tematów z hiperłączy w oknie dialogu.
- **.top** — przypisuje wszystkim formom gramatycznym przetłumaczonych nazw tematów ich formę podstawową (mianownik). Gdy temat występuje w tekście dialogu w odmienionej formie, OpenMW używa tego pliku, aby dopasować go do właściwego tematu. Formy są generowane słownikiem Hunspell ustawionym w ustawieniach Language.

Do plików trafiają tylko wpisy ze statusem Translated, w których oryginał różni się od tłumaczenia. Pliki są zapisywane w stronie kodowej ustawionej w ustawieniach Language.

### Apply Topic Tags

Kliknij słownik na pasku bocznym prawym przyciskiem myszy i wybierz Apply Topic Tags. Program przeszukuje tekst każdej odpowiedzi dialogowej w słowniku, niezależnie od jej statusu, i otacza każdy znaleziony temat dialogowy znacznikami hiperłącza, dzięki czemu tematy są w grze klikalnymi odnośnikami. Oznaczane są tylko odpowiedzi dialogowe; kwestie mówione zostają bez zmian.

Oprócz podstawowych nazw tematów program oznacza też ich odmienione formy, więc temat wspomniany w innym przypadku nadal jest odnośnikiem. Formy są odczytywane z wygenerowanego pliku .top słownika, więc jeśli chcesz oznaczać formy odmienione, najpierw uruchom Generate Localization Files. Forma odmieniona jest oznaczana tylko tam, gdzie nie nachodzi na bezpośredni odnośnik do tematu, który zawsze ma pierwszeństwo.

Operacja odświeża znaczniki: najpierw usuwa istniejące, a potem wstawia je od nowa według bieżącej listy tematów, więc ponowne uruchomienie nie zagnieżdża ani nie powiela znaczników. Każdy zmieniony wpis jest zapisywany w historii i można go cofnąć, a podsumowanie zmian trafia do logu. Opcja jest dostępna tylko dla słowników, nie dla plików lokalizacji.

### Remove Topic Tags

Kliknij słownik na pasku bocznym prawym przyciskiem myszy i wybierz Remove Topic Tags. Program usuwa wszystkie znaczniki hiperłączy tematów z przetłumaczonego tekstu każdej odpowiedzi dialogowej w słowniku i zostawia sam tekst. Każdy zmieniony wpis jest zapisywany w historii i można go cofnąć, a podsumowanie trafia do logu.

### Find/Replace

Find/Replace to osobna zakładka w lewym panelu, obok Files, Filters i Statuses. Wpisz szukany tekst w polu Search, a tekst zastępczy w polu Replace pod nim. Przycisk Aa włącza rozróżnianie wielkości liter, a przycisk .* tryb wyrażeń regularnych. Zamiana zawsze działa na polu tłumaczenia.

Replace All zamienia szukany tekst we wszystkich widocznych wpisach. Zmieniane są tylko wpisy, które tabela pokazuje po filtrowaniu — wpisy ukryte filtrem typu, statusu albo tekstu zostają bez zmian, tak samo jak wpisy tylko do odczytu z innych słowników, które pokazuje All Dicts.

Wpisy zmienione przez Replace All dostają status Replaced. Dzięki temu po zbiorczej operacji łatwo odfiltrować i przejrzeć wszystkie zmiany.

Każda zamiana jest zapisywana w historii edycji osobno. Aby cofnąć zamianę, zaznacz zmienione wpisy w tabeli Records, kliknij prawym przyciskiem myszy i wybierz Revert. Każdy wpis wraca do tekstu i statusu sprzed zamiany. Możesz też cofać zmiany w panelu History: pokazuje on zapisane zmiany zaznaczonego wpisu, od najnowszej. Kliknij zmianę prawym przyciskiem myszy i wybierz Revert, aby przywrócić wpis do tego stanu.

### EET Import

Umieść plik EET (utworzony programem ESP-ESM Translator) w folderze roboczym. Pojawi się on na pasku bocznym z pomarańczowym oznaczeniem [EET]. Kliknij go prawym przyciskiem i wybierz Import Against Source Plugin, aby zamienić go na słownik.

Plik EET zawiera tylko tekst oryginalny i przetłumaczony; nie ma struktury, której yTranslator potrzebuje, aby wstawić tłumaczenie we właściwe miejsce pluginu. Dlatego Import Against Source Plugin prosi o wskazanie pluginu, dla którego zrobiono tłumaczenie. yTranslator odczytuje z niego poprawną strukturę każdego rekordu, a potem uzupełnia tłumaczenie każdego wpisu z pliku EET: po rekordzie, jeśli plik EET go wskazuje, a w przeciwnym razie po tekście oryginału. Wynikiem jest kompletny słownik, który da się zastosować do pluginu: obok nazw przedmiotów, zaklęć i innych obiektów są w nim odpowiedzi dialogowe, wybory i komunikaty skryptów wyników dialogów, komunikaty skryptów, rangi frakcji, opisy i nazwy miejsc.

Plik EET wskazuje tylko grę, nie plugin, więc yTranslator próbuje sam znaleźć pasujący plugin na podstawie nazwy pliku i zaznacza go na liście pluginów, jeśli go znajdzie. Jeśli nie znajdzie, wybierasz plugin z listy ręcznie. Gdy tekst oryginału tłumaczenia występuje w pluginie w kilku miejscach i nie ma jednego właściwego wyboru, wpis dostaje status Ambiguous zamiast zgadywania, żebyś mógł rozstrzygnąć go sam. Anulowanie wyboru pluginu przerywa import i niczego nie zmienia.


Wygenerowany słownik jest zapisywany obok oryginalnego pliku EET i od razu pojawia się na pasku bocznym. Import działa w jedną stronę — samego pliku EET nie można edytować w yTranslatorze.

## Edycja

Kliknij wiersz w tabeli Records, aby wczytać go do edytora. Panel Original pokazuje tekst źródłowy. W panelu Translation wpisujesz tłumaczenie. Shift+Enter zatwierdza edycję i przechodzi do następnego wiersza. Ctrl+S zapisuje aktywny słownik na dysku. File → Save All zapisuje naraz wszystkie zmienione słowniki.

Po zatwierdzeniu edycji status wpisu automatycznie zmienia się na In Progress. Aby oznaczyć wpis jako gotowy, naciśnij F10 (status Translated). F9 ustawia status In Progress bez zatwierdzania.

W rekordach skryptów (SCTX/BNAM) edytor pokazuje tylko teksty w cudzysłowach, które da się przetłumaczyć, wyciągnięte ze skryptu. Struktura kodu wokół nich zostaje zachowana — edycją nie da się przypadkiem zepsuć skryptu.

Wpisy jednowierszowe możesz też edytować bezpośrednio w tabeli Records, klikając dwukrotnie kolumnę Translation. Po zatwierdzeniu automatycznie zaznacza się następny wiersz.

Panel Details pojawia się, gdy wpis ma informacje o adaptacji albo konflikcie. Dla wpisów Adapted pokazuje tłumaczenie źródłowe, które zostało przerobione. Dla wpisów Changed pokazuje stary tekst oryginału, żebyś widział, co się zmieniło. Dla wpisów Ambiguous wymienia wszystkie sprzeczne tłumaczenia.

## Wyszukiwanie na pasku narzędzi

Wpisz tekst w polu wyszukiwania, aby przefiltrować tabelę Records. Widoczne są tylko wiersze pasujące do zapytania. Przyciski przełączające sterują wyszukiwaniem:

- **Aa** — rozróżnianie wielkości liter.
- **.\*** — traktowanie zapytania jako wyrażenia regularnego.
- **All Dicts** — pokazuje też pasujące wpisy z pozostałych otwartych słowników (zob. All Dicts poniżej). Przycisk jest wyłączony przy każdym uruchomieniu yTranslatora.
- **Key / Original / Translation** — wybór kolumn do przeszukania. Kilka może być aktywnych jednocześnie.

Szukany tekst jest podświetlony w komórkach Key, Original i Translation każdego pokazanego wiersza, także wierszy aktywnego słownika, niezależnie od tego, czy All Dicts jest włączony. Podświetlenie uwzględnia Aa i .* i pojawia się tylko w włączonych kolumnach.
Naciśnij Escape albo przycisk Clear na pasku narzędzi, aby wyczyścić wyszukiwanie i znów pokazać wszystkie wiersze.

## All Dicts
Wyszukiwanie na pasku narzędzi zwykle filtruje tylko aktywny słownik. Włącz przycisk All Dicts obok Aa i .*, aby szukać tego samego tekstu we wszystkich otwartych słownikach. Gdy All Dicts jest włączony i pole wyszukiwania zawiera tekst, tabela Records pokazuje najpierw pasujące wpisy aktywnego słownika, jak dotąd, a po nich pasujące wpisy każdego z pozostałych otwartych słowników. Wiersze pozostałych słowników są wyszarzone i tylko do odczytu, a kolumna Dictionary na końcu tabeli podaje słownik, z którego pochodzi każdy z nich. Pozostałe słowniki są wypisane w kolejności otwarcia, a każdy zachowuje własną kolejność wierszy; sortowanie kolumny sortuje osobno wiersze aktywnego słownika i osobno pozostałe, więc pozostałe wiersze zawsze zostają poniżej. Wpis, którego klucz istnieje także w aktywnym słowniku, też jest wypisany. Bez tekstu w polu wyszukiwania All Dicts niczego nie zmienia.
Filtr typu, filtr statusów oraz przyciski Key, Original i Translation dotyczą wszystkich wierszy jednakowo. Liczniki w zakładkach Filters i Statuses nadal opisują tylko aktywny słownik.
Zaznaczenie wiersza z innego słownika pokazuje w edytorze jego tekst oryginalny i tłumaczenie, tylko do odczytu, aby można je było skopiować. Nigdy nie zmienia aktywnego słownika i nie ma podwójnego kliknięcia ani polecenia menu, które otwiera ten drugi słownik. Wierszy z innych słowników nie można edytować, zmieniać im statusu, cofać, tłumaczyć ani oznaczać jako przykład, a Replace All zmienia tylko wpisy aktywnego słownika. Aby pracować nad takim wpisem, otwórz jego słownik w zakładce Files.
Gdy otworzysz inny słownik, tekst wyszukiwania, Aa, .*, przyciski Key, Original i Translation oraz All Dicts zostają bez zmian. Pasujące wiersze nowego aktywnego słownika stają się edytowalnymi wierszami na górze, dopasowania poprzedniego słownika przechodzą do części tylko do odczytu, zaznaczenie w edytorze jest czyszczone, a podświetlenie zostaje. Filtry typu i statusu są nadal pamiętane osobno dla każdego słownika, a wiersze innych słowników są pokazywane z filtrami aktywnego słownika.
## Filtr statusów (zakładka Statuses)

Zakładka Statuses pokazuje listę wszystkich statusów występujących w bieżącym słowniku, każdy z kolorową kropką i licznikiem. Liczniki uwzględniają aktywny filtr typu: gdy w zakładce Filters wybrany jest tylko jeden typ rekordu, licznik każdego statusu pokazuje liczbę pasujących wpisów w tym podzbiorze, a nie w całym słowniku. Liczniki nie zależą od wyboru statusu ani od pola wyszukiwania, więc po wybraniu jednego statusu nadal widać pełne liczby dla pozostałych, a wpisywanie w pole wyszukiwania ich nie zmienia. Kliknij status, aby pokazać tylko wpisy z tym statusem. Kliknij prawym przyciskiem myszy, aby włączać i wyłączać pojedyncze statusy. Kliknij „All", aby zresetować filtr i pokazać wszystko. Filtr statusów działa niezależnie od filtra typu.

Pliki lokalizacji (.cel, .top, .mrk) nie mają statusów, więc ich wpisy mają tylko kolumny Original i Translation, a zakładka Statuses jest pusta, gdy taki plik jest otwarty.

## Filtr typów (zakładka Filters)

Zakładka Filters pokazuje typy rekordów występujące w bieżącym słowniku (CELL, DIAL, INFO, FNAM, TEXT, GMST itd.). Kliknij typ, aby pokazać tylko jego wpisy. Kliknij prawym przyciskiem myszy, aby go włączyć lub wyłączyć. Działa niezależnie od filtra statusów.

## Menu View

- **Toggle Sidebar** — pokazuje lub ukrywa cały lewy panel.
- **Toggle Bottom Panel** — pokazuje lub ukrywa obszar edytora.
- **Spell Check** — po włączeniu błędnie zapisane słowa w panelu Translation są podkreślane na czerwono. Używa słowników Hunspell ustawionych w Settings → Language. Kliknięcie prawym przyciskiem myszy na błędnie zapisanym słowie otwiera menu z maksymalnie dziesięcioma propozycjami poprawek oraz pozycją Add to dictionary: wybranie propozycji zastępuje słowo, a Add to dictionary przestaje oznaczać je jako błędne do końca sesji. Na poprawnym słowie, lub gdy Spell Check jest wyłączony, prawy przycisk myszy pokazuje zwykłe menu edycji.
- **Grammar Check** — oznacza typowe problemy bursztynowym falistym podkreśleniem (innym niż czerwone faliste podkreślenie błędów pisowni): podwójne spacje, niedomknięte cudzysłowy lub nawiasy, brak kończącego znaku interpunkcyjnego. Tekst w cudzysłowach jest wyświetlany jaśniejszym kolorem, żeby go wyróżnić.
- **Whitespace Markers** — wyświetla w panelach edytora spacje jako kropki, a końce wierszy jako znaki akapitu.
- **Sync Scrolling** — wiąże przewijanie paneli Original i Translation, więc pozostają wyrównane, gdy przewijasz którykolwiek z nich. Ustawienie jest zapamiętywane między sesjami.

## Skróty klawiszowe

- `Ctrl+S` — zapisuje bieżący słownik na dysku.
- `F8` — kopiuje tekst oryginału do pola tłumaczenia (status In Progress). Gdy zaznaczonych jest kilka wierszy, działa na każdy z nich.
- `F9` — ustawia status In Progress. Gdy zaznaczonych jest kilka wierszy, działa na każdy z nich.
- `F10` — ustawia status Translated. Gdy zaznaczonych jest kilka wierszy, działa na każdy z nich.
- `Del` — przywraca w zaznaczonym wpisie tekst oryginału i ustawia status Untranslated. Gdy zaznaczonych jest kilka wierszy, działa na każdy z nich.
- `Shift+Enter` — zatwierdza bieżącą edycję (status In Progress) i zaznacza następny wiersz.
- `Ctrl+Down` — to samo co Shift+Enter.
- `Ctrl+Up` — zaznacza poprzedni wiersz.
- `Escape` — czyści pole wyszukiwania.

## Adnotacje

Zakładka Annotations pokazuje informacje o kontekście zaznaczonego wpisu. Aktualizuje się automatycznie, gdy zaznaczasz wiersz w tabeli Records.

Dla wpisów INFO panel pokazuje imię i płeć NPC, który mówi daną kwestię, jeśli są znane. Wpisy z imionami NPC pokazują w ten sam sposób imię i płeć postaci, więc od razu widać, czy imię należy do mężczyzny, czy do kobiety; ta informacja pojawia się w słownikach utworzonych po tej zmianie. Dla wpisów FNAM broni, pancerzy, ubrań i książek panel pokazuje identyfikator zaklęcia, jeśli przedmiot jest zaklęty. Te dane pomagają wybrać poprawne formy gramatyczne w językach, w których płeć albo właściwości przedmiotu wpływają na tłumaczenie.

Panele Original i Translation podświetlają też rozpoznane terminy w tekście. Nazwy tematów dialogowych są niebieskie, ale tylko podczas edycji tematu dialogowego albo odpowiedzi dialogowej; w pozostałych typach rekordów niebieskiego podświetlenia nie ma. Terminy słowniczka z wczytanych słowników bazowych są zielone, a odmienione formy tematów mają własny kolor; oba te podświetlenia działają we wszystkich typach rekordów. Odnośniki do tematów i terminy słowniczka pochodzą tylko z wpisów ze statusem Translated. Przyciski obok przycisku Next sterują tym, co jest oznaczane w edytorze tłumaczenia. H, I i G włączają i wyłączają podświetlenie hiperłączy, form odmienionych i słowniczka; wyłączenie jednego pozwala, by to samo słowo przejęło podświetlenie o niższym priorytecie, więc po wyłączeniu hiperłączy słowo, które jest jednocześnie tematem i formą odmienioną, pokazuje podświetlenie formy odmienionej. Te wybory są zapamiętywane między sesjami. S, Gr i W przełączają sprawdzanie pisowni, sprawdzanie gramatyki i znaczniki białych znaków, tak samo jak odpowiednie pozycje w menu View, więc oba miejsca zawsze pokazują ten sam stan.

Gdy w folderze roboczym jest wczytany co najmniej jeden plik lokalizacji (.top albo .mrk), zakładka Annotations dodaje sekcję Inflection dotyczącą tłumaczenia bieżącego wpisu. Gdy w tekście występuje dowolna forma tematu, sekcja wymienia wszystkie znane formy tego tematu, nie tylko tę obecną, więc od razu widać pełną odmianę. Zakładka jest tabelą z dwiema kolumnami: pierwsza pokazuje każdą adnotację, druga plik źródłowy, z którego pochodzi; szerokość kolumn można zmieniać. Kliknięcie wpisu kopiuje formę podstawową. Sekcja pojawia się zarówno podczas edycji słownika, jak i podczas przeglądania pliku lokalizacji.

## Tłumaczenie maszynowe

Zakładka Auto Translate w lewym dolnym rogu służy do tłumaczenia maszynowego. Wybierz dostawcę z listy, a potem kliknij Translate, aby wpisać propozycję tłumaczenia w pole tłumaczenia.

- **CTranslate2** — model tłumaczenia offline działający lokalnie. Obsługuje bułgarski, kataloński, chorwacki, czeski, duński, niderlandzki, fiński, francuski, galicyjski, niemiecki, węgierski, włoski, norweski (bokmål), polski, portugalski (Brazylia), portugalski (Portugalia), rumuński, rosyjski, serbski, słowacki, słoweński, hiszpański (Ameryka Łacińska), hiszpański (Hiszpania), szwedzki, turecki i ukraiński. Na fiński można tłumaczyć, ale nie ma dla niego słownika do sprawdzania pisowni. Nie wymaga połączenia z internetem. Model musi znajdować się w folderze `models/` obok programu.
- **Dostawcy internetowi** — usługi online, takie jak DeepL, Google Translate i Claude. Każda wymaga klucza API ustawionego w Settings → Auto Translation. Język źródłowy jest odczytywany automatycznie z ustawień Language. DeepL przyjmuje zarówno klucze Free (zakończone na :fx), jak i klucze planów płatnych; yTranslator wysyła każdy klucz na odpowiedni serwer DeepL. DeepL nie obsługuje katalońskiego, chorwackiego, galicyjskiego ani serbskiego; tłumaczenie na któryś z nich lub z któregoś z nich przez DeepL pokazuje błąd zamiast sugestii. Każdy dostawca internetowy ma własną listę języków, a język spoza niej pokazuje podobny błąd z nazwą języka. DeepL tłumaczy portugalski (Brazylia) jako PT-BR, portugalski (Portugalia) jako PT-PT, hiszpański (Ameryka Łacińska) jako ES-419, a hiszpański (Hiszpania) jako ES; Google Translate nie rozróżnia tych regionów i oba języki portugalskie tłumaczy jako portugalski, a oba hiszpańskie jako hiszpański.

Gdy wybrany dostawca jest usługą AI z kilkoma modelami do wyboru, w wierszu pod listą dostawców pojawia się lista modeli. Wybierasz na niej model, który wykona tłumaczenie, spośród modeli oferowanych przez dostawcę. Wybrany model jest zapamiętywany osobno dla każdego dostawcy i przywracany, gdy następnym razem wybierzesz tego dostawcę. Dostawcy bez wyboru modelu (CTranslate2 i proste usługi tłumaczeniowe) nie pokazują tej listy. Jeśli model zapamiętany dla dostawcy nie jest już oferowany, pozostaje na początku listy, a czerwony komunikat pod wierszem modelu informuje, że zapamiętany model nie jest już oferowany, i prosi o wybór innego modelu; komunikat znika, gdy wybierzesz model oferowany przez dostawcę.

Obok listy modeli jest przycisk Refresh. Jeśli dostawca udostępnia listę swoich modeli, kliknięcie Refresh łączy się z usługą i zastępuje listę modelami dostępnymi obecnie na twoim koncie. Wybrany model pozostaje wybrany. Jeśli odświeżona lista już go nie zawiera, model pozostaje na początku listy z czerwonym komunikatem i nadal jest używany do tłumaczenia, dopóki nie wybierzesz innego modelu. Jeśli odświeżenie się nie powiedzie — na przykład gdy nie ustawiono klucza API albo usługa jest niedostępna — dotychczasowa lista zostaje, a przyczyna jest podana w obszarze wyników panelu.

Po udanym tłumaczeniu wpis dostaje status Generated. Przejrzyj wynik i ustaw status Translated, gdy jesteś z niego zadowolony.
Gdy dostawca internetowy odrzuca żądanie, bo z twojej sieci przychodzi zbyt wiele zapytań, pole sugestii panelu Auto Translate pokazuje błąd z informacją, że dostawca ogranicza liczbę zapytań lub blokuje tę sieć, na przykład VPN. Najczęściej zdarza się to w Google Free, który ogranicza liczbę żądań na adres, a wiele VPN dzieli jeden adres. Spróbuj ponownie później, wyłącz VPN albo wybierz innego dostawcę.

Kolejnych dostawców można dodać, umieszczając plik konfiguracyjny w folderze `providers/` obok programu.

## Statusy wpisów

Każdy wpis słownika ma status. Tylko wpisy **Translated** są stosowane przez Convert Plugin i Create Patch Plugin — pozostałe są pomijane. Ręcznie możesz ustawić **Copy Original**, **Set In Progress**, **Set Translated**, **Set Untranslated** albo **Set Error** z menu kontekstowego zaznaczonych wierszy w tabeli Records. Copy Original, Set In Progress, Set Translated i Set Untranslated mają też skróty klawiszowe (F8, F9, F10 i Del), widoczne obok pozycji menu, a każda z tych akcji działa na wszystkie zaznaczone wiersze. Set Untranslated czyści tłumaczenie i ustawia status Untranslated, tak samo jak klawisz Del. To samo menu ma też **Revert**, który przywraca każdy zaznaczony wpis do poprzedniego tekstu i statusu z historii edycji.

Menu kontekstowe pozwala też nauczyć dostawcę AI twojego stylu. Kliknij prawym przyciskiem myszy jeden lub więcej rekordów i wybierz **Mark as Example**, aby zapisać ich oryginał i bieżące tłumaczenie jako wzorcowe pary. Gdy zaznaczony rekord jest już zapisany, ta sama pozycja nazywa się **Unmark Example** i usuwa go. Możesz mieć naraz najwyżej dwadzieścia przykładów; jeśli spróbujesz oznaczyć więcej, nadmiarowe zaznaczenie zostanie pominięte, a komunikat wyjaśni, że osiągnięto limit. Przykładem może być rekord z dowolnym statusem, a wszystkie zapisane przykłady są wysyłane do dostawców AI razem z tłumaczeniem. Zarządzasz nimi w Settings → Auto Translation → Examples.

- **Translated** — tłumaczenie jest zatwierdzone. To jedyny status, który trafia do wyniku Convert Plugin i Create Patch Plugin.
- **Untranslated** — tłumaczenia nie ma. Pola oryginału i tłumaczenia zawierają ten sam tekst.
- **In Progress** — ustawiany automatycznie, gdy edytujesz tłumaczenie. Oznacza, że praca się zaczęła, ale wpis nie jest jeszcze zatwierdzony.
- **Generated** — ustawiany, gdy przycisk Auto Translate wpisze tłumaczenie. Przejrzyj wynik i ustaw Translated, jeśli jest poprawny.
- **To Verify** — ustawiany przez Make Base Dictionary (tryb Partial), gdy oryginał i tekst w twoim języku są identyczne, ale nie wykryto angielskich słów. Może to być nazwa własna, której nie trzeba tłumaczyć, albo nieprzetłumaczony wpis w języku, który ma słowa wspólne z angielskim. Sprawdź ręcznie.
- **Changed** — tekst oryginału w pluginie źródłowym różni się od tekstu, który był tłumaczony. Dotychczasowe tłumaczenie może już nie pasować. Porównaj bieżący oryginał ze starym oryginałem pokazanym w panelu Details.
- **Adapted** — w słowniku bazowym nie znaleziono wpisu z pasującym kluczem, ale tłumaczenie pochodzi z innego wpisu z identycznym tekstem oryginału. Tłumaczenie może nie pasować do tego kontekstu. Panel Details pokazuje, z którego wpisu zostało przejęte.
- **Outdated** — jak Changed, ale wpis nie był zatwierdzony jako Translated, zanim tekst źródłowy się zmienił.
- **Ambiguous** — kilka wpisów słownika bazowego proponuje różne tłumaczenia tego samego tekstu oryginału. Panel Details wymienia wszystkie propozycje. Wybierz właściwą i ustaw Translated.
- **Reused** — słownik bazowy miał pasujący tekst oryginału pod innym kluczem. Tłumaczenie zostało skopiowane z tamtego wpisu.
- **Propagated** — po zatwierdzeniu tłumaczenia wszystkie wpisy z tym samym tekstem oryginału (łącznie z zatwierdzanym wpisem) zostały do niego dopasowane. Ten status dostaje zarówno wpis źródłowy, jak i wszystkie docelowe. Propagacja działa także wtedy, gdy tłumaczenie jest identyczne z oryginałem (nazwa własna). Edycja jednego wpisu z już rozpropagowanej grupy ponownie rozsyła nowy tekst do całej grupy, więc duplikaty pozostają zgodne. Wpisy, którym ręcznie nadano inny status końcowy, zostają bez zmian, tak samo wpisy, które mają już to samo tłumaczenie; wpis jest też pomijany, jeśli jego typ rekordu nie zmieści tekstu w swoim limicie bajtów (np. długie tłumaczenie nie trafi do pola nazwy z krótkim limitem).
- **Replaced** — tłumaczenie zmieniła operacja Replace All. Przejrzyj wynik i ustaw Translated, gdy jesteś z niego zadowolony.
- **Missing** — podczas Make Base Dictionary ten rekord był w pliku obcojęzycznym, ale nie znaleziono odpowiadającego mu rekordu w pliku w twoim języku. Wymaga ręcznego tłumaczenia.
- **Heuristic** — podczas Make Base Dictionary ta komórka lub ten temat zostały dopasowane heurystyką silnika tłumaczenia, a nie dokładnym parowaniem rekordów. Dopasowanie może być błędne. Sprawdź tłumaczenie i ustaw Translated, jeśli jest poprawne.
- **Duplicate** — ten sam klucz wystąpił w pluginie źródłowym więcej niż raz. Zapisywane jest tylko pierwsze wystąpienie.
- **Mismatch** — podczas Make Base Dictionary rekord był w pliku w twoim języku, ale nie miał odpowiednika w pliku obcojęzycznym. Tylko informacja; nic nie trzeba robić.
- **Error** — tłumaczenia nie da się zapisać w pluginie, bo przekracza maksymalną długość w bajtach dla tego typu podrekordu, zawiera niedozwolony znak albo znak, którego nie ma w stronie kodowej pluginu. Wiersz walidacji na dole podaje konkretną przyczynę. Wpis z tym statusem nie jest propagowany do innych wpisów. Popraw tłumaczenie, aby usunąć błąd.

## Plik logu i opcje uruchamiania

Wszystko, co pojawia się w zakładce Log, jest też zapisywane do pliku yTranslator.log w folderze tymczasowym (tym, na który wskazuje %TEMP%). Plik jest zakładany od nowa przy każdym uruchomieniu yTranslatora, a każdy wiersz ma godzinę zapisu, więc możesz go mieć otwartego w edytorze tekstu, dołączyć do zgłoszenia błędu albo przeszukać po zamknięciu okna.

yTranslatora można uruchomić z wiersza poleceń z tymi opcjami:

- `--console` wypisuje na bieżąco każdy wiersz logu w oknie wiersza poleceń, z którego uruchomiono yTranslatora.
- `--debug` dodaje dodatkowe wiersze diagnostyczne, oznaczone [debug], z operacji takich jak tworzenie słowników i konwersja pluginów. Domyślnie są wyłączone i przydają się tylko przy zgłaszaniu albo badaniu problemu.
- `--dump-state <plik.json> --steps <kroki.json> [--settings <yTranslator.ini>]` zapisuje stan paneli yTranslatora do pliku JSON i kończy działanie bez pokazywania okna. Wykonuje kroki z pliku kroków jeden po drugim, tymi samymi akcjami co okno: `open` (plik słownika podany w `path`), `select` (wiersz tabeli podany w `row`, zapisany jako TYP:KLUCZ, na przykład `CELL:Balmora`), `type` (tekst `text` wpisany w edytor tłumaczenia), `commit` (przycisk Apply), `copy_original`, `set_status` (`status` to `in_progress` albo `translated`), `set_untranslated`, `type_filter` i `status_filter` (kliknięcie wiersza filtra o nazwie `label`), `search` (opcjonalne `text`, `case_sensitive`, `regex`, `all_dicts` i `columns` z wartościami `key`, `original` i `translation`) oraz `dump` (opcjonalne `name`). Każdy krok `dump` dodaje do pliku listę Files, tabelę Records z filtrami, panele edytora z podświetlonymi fragmentami, adnotacje, historię i tekst walidacji, listę dostawców Auto Translate, podgląd, pasek stanu i koniec logu. Ustawienia są czytane z tymczasowej kopii yTranslator.ini (albo pliku podanego w `--settings`), więc sam plik nigdy się nie zmienia. Nic nie jest zapisywane, folder roboczy nie jest skanowany, a Auto Translate nie wysyła żadnego zapytania. Kod wyjścia to 0, gdy każdy krok się wykonał i plik został zapisany, 1, gdy brakuje pliku ustawień, krok się nie powiódł (wykonywanie kończy się na nim, a plik nadal wymienia dotychczasowe kroki) albo nie udało się zapisać pliku, i 2, gdy opcje lub plik kroków są błędne. Przeznaczone do automatycznych sprawdzeń.

## Ustawienia

Ustawienia otwierasz skrótem Ctrl+, albo z menu Tools. Dostępne są cztery strony:

- **Appearance** — wybór jasnego albo ciemnego motywu.
- **Shortcuts** — zmiana skrótów klawiszowych wszystkich akcji. Konflikty są podświetlane na czerwono.
- **Language** — ustawienie języka obcego (źródłowego) i twojego języka (docelowego); obie listy są ułożone alfabetycznie, a angielski jest na nich jak każdy inny język, więc może być językiem obcym albo twoim językiem (tłumaczenie pluginu rosyjskiego lub polskiego na angielski działa jak każdy inny kierunek). Wybór słownika do sprawdzania pisowni w panelu Translation. Ustawienie słownika angielskiego używanego w trybie Partial operacji Make Base Dictionary. Wiersz Encoding pokazuje, jakiego kodowania używa wybrany język docelowy przy odczycie i zapisie tekstu pluginów (języki Europy Środkowej i Wschodniej, takie jak chorwacki, czeski, węgierski, polski, rumuński, słowacki i słoweński, używają Windows-1250; języki zapisywane cyrylicą, takie jak bułgarski, rosyjski, serbski i ukraiński, używają Windows-1251; języki zachodnioeuropejskie używają Windows-1252; turecki używa Windows-1254). Kodowanie wynika z twojego języka i jest pokazane tylko informacyjnie; nic z niego nie jest zapisywane. Wiersz Spell Check pod nim informuje, czy wybrany słownik twojego języka się wczytuje i który to słownik, więc brakujący albo nieczytelny słownik widać bez opuszczania strony.
- **Auto Translation** — pięć zakładek. Local Models pokazuje zainstalowane modele tłumaczenia offline i obsługiwane przez nie języki. Web Providers pokazuje wszystkie znalezione usługi online z polem na klucz API każdej z nich i wskaźnikiem, czy dostawca jest skonfigurowany i gotowy do użycia; wybór modelu jest w panelu Auto Translate, nie tutaj. Prompt zawiera polecenie systemowe wysyłane do dostawców AI; jest to jedno polecenie wspólne dla wszystkich dostawców AI, a przycisk Reset to Default przywraca polecenie wbudowane. Polecenie jest szablonem: może zawierać symbole zastępcze dla języka źródłowego i docelowego, dla oznaczonych przykładów i dla znanych tematów dialogowych, a każdy symbol jest wypełniany przy wysyłaniu tłumaczenia. Jeśli usuniesz symbol zastępczy, ta część po prostu zostanie pominięta. Preview to zakładka tylko do odczytu pokazująca pełne polecenie dokładnie w takiej postaci, w jakiej zostanie wysłane, z wypełnionymi językami i przykładami; tematy dialogowe zależą od tłumaczonego wpisu, więc są tylko zaznaczone, a nie wymienione. Examples wymienia pary tłumaczeń oznaczone jako wzorce stylu dla AI, każdą z oryginałem, tłumaczeniem i przyciskiem Remove do usunięcia. Gdy nie oznaczyłeś żadnego przykładu, zakładka wyświetla odpowiedni komunikat, a lista mieści najwyżej dwadzieścia przykładów.
