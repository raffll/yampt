# yampt — Instrukcja wiersza poleceń

Narzędzie wiersza poleceń do zbiorczego tłumaczenia pluginów ESM/ESP do Morrowinda.

Polecenia i opcje są podane po angielsku, tak jak przyjmuje je program.

## Użycie

```
yampt.exe <polecenie> [opcje]
```

Uruchomienie yampt bez argumentów wypisuje numer wersji.

## Polecenia

### --make

Wyciąga cały tekst do tłumaczenia z jednego lub kilku pluginów i zapisuje plik słownika. Każdy wpis zaczyna ze statusem Untranslated (stary i nowy tekst są identyczne).

```
yampt.exe --make -f "Plugin.esp"
yampt.exe --make -f "Plugin.esp" -o "output.json"
yampt.exe --make -f "Plugin.esp" -d "base.json"
```

Gdy podasz słownik bazowy opcją `-d`, wpisy pasujące kluczem albo tekstem oryginału dostają tłumaczenia z bazy. Bez `-d` powstaje surowy słownik. Jeśli nie podasz `-o`, plik wynikowy dostaje nazwę pluginu wejściowego z rozszerzeniem `.json`.

### --make-base

Porównuje dwie wersje językowe tego samego pluginu i tworzy z nich pary tłumaczeń. Kierunek jest zawsze z języka obcego na twój. Wymaga dokładnie dwóch plików w `-f`, w tej kolejności: pierwszy to wersja obcojęzyczna (jej tekst staje się `old_text`), drugi to wersja w twoim języku (jej tekst staje się `new_text`).

```
yampt.exe --make-base -f "Morrowind_EN.esm" "Morrowind_PL.esm"
yampt.exe --make-base -f "Foreign.esm" "Native.esm" --partial
yampt.exe --make-base -f "Foreign.esm" "Native.esm" --translate "models/nllb-600M"
```

Plik wynikowy dostaje nazwę automatycznie, z przyrostkiem `.BASE.json`.

Dwa tryby decydują, co się dzieje z wpisami o identycznym tekście:

- **Full** (domyślny) — identyczne wpisy są traktowane jak nazwy własne i dostają status Translated.
- **Partial** (opcja `--partial`) — identyczne wpisy są sprawdzane w słowniku angielskim. Wpisy zawierające angielskie słowa dostają status Untranslated. Wpisy bez angielskich słów dostają status To Verify.

Opcja `--translate` wczytuje model tłumaczenia ze wskazanego folderu. Gdy jest włączona, niedopasowane nazwy wnętrz są tłumaczone i porównywane z kandydatami w twoim języku na podstawie wspólnych słów. Poprawia to dopasowanie komórek w językach, w których nazwy komórek są w pełni przetłumaczone.

### --merge

Łączy kilka słowników w jeden. Ostatni słownik na liście ma najwyższy priorytet — jego wpisy wygrywają, gdy klucze się powtarzają.

```
yampt.exe --merge -d "dict1.json" "dict2.json" "dict3.json" -o "merged.json"
```

Opcja `-o` jest wymagana. Słowniki XML nie są już obsługiwane.

### --convert

Wstawia tłumaczenia ze słowników do pluginu. Używane są tylko wpisy ze statusem Translated. Wynik to kopia oryginalnego pluginu z podmienionymi przetłumaczonymi rekordami. Oryginalny plik nie jest zmieniany.

```
yampt.exe --convert -f "Plugin.esp" -d "base.json" "user.json"
yampt.exe --convert -f "Plugin.esp" -d "merged.json" -s "_translated"
```

Opcja `-s` dodaje przyrostek do nazwy pliku wynikowego (np. `Plugin_translated.esp`). Bez niej wynik zastępuje plik wejściowy. Możesz podać kilka słowników — są łączone wewnętrznie, a wygrywa ostatni.

### --create

Działa jak --convert, ale wynik zawiera tylko rekordy, które faktycznie się zmieniły. Użyj tego, aby zrobić lekką łatkę z tłumaczeniem, wczytywaną razem z oryginalnym pluginem.

```
yampt.exe --create -f "Plugin.esp" -d "base.json" -s "_patch"
```

Plik wynikowy nazywa się `Plugin.CREATED.esp` (na podstawie nazwy pliku wejściowego).

### --make-loc

Tworzy pliki lokalizacji (.cel, .mrk, .top) ze słownika. OpenMW używa ich do wyświetlania przetłumaczonych nazw komórek, rozwiązywania tematów w hiperłączach i dopasowywania odmienionych form tematów.

```
yampt.exe --make-loc -d "base.json" --language PL
yampt.exe --make-loc -d "base.json" --language DE --esm-name "Morrowind"
```

Opcja `--language` podaje kod języka docelowego (wyznacza stronę kodową i słownik Hunspell używany do odmiany). Opcja `--esm-name` zastępuje nazwę ESM używaną w nazwach plików wynikowych — domyślnie jest brana z nazwy pliku słownika.

### --apply-tags

Obejmuje odwołania do tematów dialogowych w przetłumaczonym tekście słownika znacznikami hiperłączy, aby gra pokazywała te frazy jako klikalne linki dialogowe. Lista tematów pochodzi z wpisów tematów dialogowych tego samego słownika, a każdy przetłumaczony wpis jest przeszukiwany pod kątem fraz pasujących do tematu. Pasujące frazy są obejmowane znacznikami z poszanowaniem granic słów, a gdy kilka tematów się nakłada, wybierane jest najdłuższe dopasowanie.

```
yampt.exe --apply-tags -d "dict.json"
yampt.exe --apply-tags -d "dict.json" -o "tagged.json"
```

Operacja odświeża znaczniki: najpierw usuwa te, które już są w przetłumaczonym tekście, a potem wstawia je na nowo z bieżącej listy tematów. Kolejne uruchomienia dają ten sam wynik i nigdy nie zagnieżdżają ani nie powielają znaczników. Bez `-o` wynik nadpisuje słownik wejściowy, w przeciwnym razie trafia pod podaną ścieżkę. Program zapisuje w logu podsumowanie: ile wpisów się zmieniło i ile znaczników wstawiono.

## Opcje

- `-f <ścieżka>` — plik pluginu wejściowego. Można podać kilka razy dla --make i --convert.
- `-d <ścieżka>` — plik słownika. Można podać kilka razy (są łączone wewnętrznie). Dla --apply-tags to słownik, w którym wstawiane są znaczniki.
- `-o <ścieżka>` — ścieżka wynikowa (wymagana dla --merge, opcjonalna dla --make i --apply-tags; bez niej --apply-tags nadpisuje słownik wejściowy).
- `-s <przyrostek>` — przyrostek dodawany do nazwy pliku wynikowego (używany z --convert).
- `--translate <folder_modelu>` — wczytuje model tłumaczenia do heurystycznego dopasowania komórek w --make-base.
- `--partial` — tryb Partial dla --make-base (sprawdza identyczne wpisy w słowniku angielskim).
- `--language <kod>` — kod języka docelowego (używany z --make-loc do wyznaczenia strony kodowej i słownika Hunspell).
- `--esm-name <nazwa>` — zastępuje nazwę ESM używaną w nazwach plików wynikowych (używany z --make-loc).
- `--debug` — włącza szczegółowe logowanie (pokazuje ślady parsera skryptów i wewnętrzną diagnostykę).

## Przykłady

Słownik bazowy z angielskiego i polskiego Morrowinda (najpierw obcy, potem twój język):

```
yampt.exe --make-base -f "Morrowind_EN.esm" "Morrowind_PL.esm"
```

Słownik bazowy z silnikiem tłumaczenia dla lepszego dopasowania komórek:

```
yampt.exe --make-base -f "Morrowind_EN.esm" "Morrowind_PL.esm" --translate "models/nllb-600M"
```

Połączenie trzech słowników (Bloodmoon wygrywa z Tribunalem, a ten z Morrowindem):

```
yampt.exe --merge -d "Morrowind.json" "Tribunal.json" "Bloodmoon.json" -o "merged.json"
```

Konwersja pluginu z użyciem połączonego słownika:

```
yampt.exe --convert -f "MyMod.esp" -d "merged.json"
```

Utworzenie pluginu-łatki:

```
yampt.exe --create -f "MyMod.esp" -d "merged.json"
```

Wyciągnięcie surowego słownika z pluginu:

```
yampt.exe --make -f "MyMod.esp"
```

Wyciągnięcie słownika z zastosowaniem słownika bazowego:

```
yampt.exe --make -f "MyMod.esp" -d "merged.json"
```

Utworzenie plików lokalizacji dla polskiego:

```
yampt.exe --make-loc -d "Morrowind_en_pl.json" --language PL
```

Wstawienie znaczników tematów dialogowych w słowniku na miejscu:

```
yampt.exe --apply-tags -d "Morrowind_en_pl.json"
```
