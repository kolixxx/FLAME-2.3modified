# FLAME 2.3 Modified (неофициальная сборка)

**English:** [README.md](README.md)

**Это не официальный релиз.** В репозитории — слегка пропатченная сборка [FLAME 2.3](https://flame.ee.ethz.ch/) (Flow-Level Anomaly Modeling Engine) от **ETH Zurich / CSG–TIK**, чтобы программа **собиралась и работала на Ubuntu 18.04** с GCC 7 и встроенным **Python 2.7**.

Оригинальный архив: [flame-2.3.tar.gz](https://flame.ee.ethz.ch/flame-2.3.tar.gz)

## Авторы оригинала (ETH)

FLAME разработан Dominik Uebersax, Evelyn Leuenberger, Arno Wagner и Daniela Brauckhoff. См. [CREDITS.txt](CREDITS.txt).

Статья: [Brauckhoff et al., USENIX CSET 2008](https://www.usenix.org/legacy/event/cset08/tech/full_papers/brauckhoff/brauckhoff_html/)

## Что изменено в этой версии

**Логика FLAME не менялась** — те же 9 программ и те же пайплайны. Исправлена только совместимость со средой сборки и примеры в `test/`:

| Область | Изменение |
|---------|-----------|
| `src/HashedTable.h` | `static constexpr` для GCC 7+ |
| `src/FlowGenerator.cpp`, `src/FlowModifier.cpp` | Инициализация embedded Python 2.7 (`Py_SetPythonHome`, `PyRun_String`, `__builtins__`) |
| `test/generate.py`, `test/modify.py` | Отступы Python 2; `self.MAX_FLOWS`; сохранение flows в `modify.py` |
| `test/inject.sh` | Правильный порядок аргументов `FlowMerger`; префикс выходного файла Writer |
| `test/run_tests.sh`, `test/test2_modify.sh` | Автотесты офлайн (новые файлы) |

Полный список: [PATCHES.txt](PATCHES.txt)

## Лицензия

Проект распространяется под **теми же лицензиями, что и оригинальный FLAME**: GNU GPL v2 и Modified BSD. См. [GPL.txt](GPL.txt), [COPYING.txt](COPYING.txt), [MBSD.txt](MBSD.txt).

При распространении и изменении кода необходимо соблюдать эти лицензии. Данный репозиторий **не отменяет** авторские права ETH на исходный код FLAME.

## Отказ от ответственности

- **Нет связи** с ETH Zurich, CSG или авторами оригинального FLAME.
- Оригинальный FLAME **не поддерживается с ~2010 года**; используйте на свой риск.
- Патчи и документация предоставляются **«как есть»**, без каких-либо гарантий.
- Сопровождающий этого форка — независимый участник; все торговые марки принадлежат их владельцам.

## Быстрый старт (Ubuntu 18.04)

```bash
sudo apt install build-essential g++ make python2.7 python2.7-dev \
  libboost-all-dev libbz2-dev bzip2

git clone https://github.com/kolixxx/FLAME-2.3modified.git
cd FLAME-2.3modified
./configure PYTHON=python2.7 --with-boost-python=boost_python-py27
make -j$(nproc)
sudo make install

export PYTHONHOME=/usr
cd test
bash run_tests.sh   # ожидание: PASS=9 FAIL=0 SKIP=1
```

Подробная установка: [installationFlameMod.adoc](installationFlameMod.adoc)  
Справочник по командам: [manual.adoc](manual.adoc)

## Структура репозитория

| Путь | Назначение |
|------|------------|
| `src/` | Исходники C++ (9 программ FLAME) |
| `test/` | Примеры Python (`generate.py`, `modify.py`) и shell-скрипты |
| `PATCHES.txt` | Список отличий от upstream ETH 2.3 |
| `INSTALL.txt` | Оригинальная инструкция ETH |
