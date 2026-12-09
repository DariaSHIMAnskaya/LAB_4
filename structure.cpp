#include <stdio.h>
#include <string.h>
#include <stdlib.h>

//объявление переменной типа структура
struct Drob
{
    int chsl;
    int znam;
};
struct Persona
{
    char Surname[100];
    char Name[100];
    size_t age;
    size_t ID;
};

//ПРИМЕР №1 – Инициализация в момент объявления.

int main()
{
struct Drob d1 = {1,2};

int sizeMem = sizeof(d1);
d1.chsl = 5;
d1.znam = 8;

printf("1. Drob { %d/%d } \n", d1.chsl,d1.znam);

//ПРИМЕР №2 – Прямое изменение полей структуры prsA
struct Persona prsA = {"Gartvig","Vika", 18, 1109348};
prsA.age = 26;
prsA.ID = 123400067;
strcpy(prsA.Name, "Vlad");
strcpy(prsA.Surname, "Boyarov");

printf("2. FI = {%s %s}, age = %d, ID = %d \n", prsA.Surname, prsA.Name, prsA.age, prsA.ID);

//ПРИМЕР №3 – Заполнение prsB и копирование структуры целиком в prsA
struct Persona prsB;
prsB.age = 26;
prsB.ID = 123400067;
strcpy(prsB.Name, "Vlad");
strcpy(prsB.Surname, "Boyarov");

//копируем все поля из prsB в prsA
prsA = prsB;

printf("3. FI = {%s %s}, age = %d, ID = %d \n", prsA.Surname, prsA.Name, prsA.age, prsA.ID);

//ПРИМЕР №4 – Указатель на существующую структуру
struct Persona *prsC = NULL;
prsC = &prsA; //указатель теперь ссылается на память переменной prsA

//обращаемся к полям
prsC->age = 25;
prsC->ID = 11103043;
strcpy(prsC->Name, "Sergey");
//ОТВЕТ НА ВОПРОС: Обращение к полю через указатель с помощью оператора точка
//Сначала разыменовываем указатель (*prsC) в скобках, затем ставим точку:
strcpy((*prsC).Surname, "Petrov");

//Так как prsC менял данные по адресу prsA, сама prsA тоже изменилась
printf("4. FI = {%s %s}, age = %d, ID = %d \n", (*prsC).Surname, prsA.Name, prsA.age, prsA.ID);

//ПРИМЕР №5 - Указатель и динамическая память (malloc / free)
//переиспользуем указатель prsC, выделив для него новую память
prsC = (struct Persona*) malloc(sizeof(struct Persona));

prsC->age = 28;
prsC->ID = 55566677;
strcpy(prsC->Name, "Dmitry");
strcpy(prsC->Surname, "Smirnov");

printf("5. FI = {%s %s}, age =%d, ID = %d \n", prsC->Surname, prsC->Name, prsC->age, prsC->ID);

free(prsC);  //обязательно освобождаем память

return 0;
}


