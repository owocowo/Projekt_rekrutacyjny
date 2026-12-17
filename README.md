Projekt rekrutacyjny KNR

Turtlesim

Założenia projektu

Celem projektu jest stworzenie systemu autonomicznego sterowania żółwiami w środowisku symulacyjnym Turtlesim z wykorzystaniem ROS 2 i C++. Program będzie umożliwiał wybór jednego z dwóch trybów pracy.

Tryb 1 – Autonomous Catch & Follow

W losowych miejscach na planszy pojawiają się nowe żółwie.

Główny żółw automatycznie wybiera najbliższy cel i przemieszcza się w jego kierunku.

Po osiągnięciu określonej odległości od celu żółw zostaje złapany i usunięty z symulacji.

Drugi żółw automatycznie podąża za głównym żółwiem, dostosowując kierunek i prędkość ruchu oraz utrzymując określoną odległość.

Tryb 2 – Manual Catch & Follow

W losowych miejscach na planszy pojawiają się nowe żółwie.

Głównym żółwiem steruje użytkownik za pomocą klawiatury.

Użytkownik może łapać żółwie poprzez zbliżanie się do nich.

Złapane żółwie są automatycznie usuwane z symulacji.

Drugi żółw autonomicznie podąża za żółwiem sterowanym przez użytkownika, dostosowując kierunek i prędkość ruchu oraz utrzymując określoną odległość.



Technologie i narzędzia

ROS 2 Jazzy

C++

Turtlesim

Ubuntu 24.04 (WSL 2)

Status projektu

Projekt w trakcie realizacji.
