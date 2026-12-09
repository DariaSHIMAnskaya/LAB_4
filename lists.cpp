#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

struct point
{
    int x;
    int y;
    struct point *next; //тип узла - самоадресуемая структура
                        //в структуру struct point добавим поле
};

//вспомогательная функция для удобного вывода списка на экран
void printList(struct point *head)
{
    struct point *ptrIx = head;
    while (ptrIx)
    {
        printf("point(%d,%d) ", ptrIx->x, ptrIx->y);
        ptrIx = ptrIx->next;
    }
    printf("\n");
}

/* БЛОК 1 */

//1. НЕРАБОЧИЙ вариант (передача указателя по значению)
void addToHead_1(struct point *list, int x, int y)
{
    struct point *PtrIx = (struct point*) malloc(sizeof(struct point));
    if (PtrIx)
    {
        PtrIx->x = x;
        PtrIx->y = y;
        PtrIx->next = NULL;
        if (list == NULL)
            list = PtrIx;
        else
        {
            PtrIx->next = list;
            list = PtrIx;
        }
    }
}
//2. РАБОЧИЙ вариант (возвращает новую голову списка)
struct point * addToHead_2(struct point *list, int x, int y)
{
    struct point *PtrIx = (struct point*) malloc(sizeof(struct point));
    if (PtrIx)
    {
        PtrIx->x = x;
        PtrIx->y = y;
        PtrIx->next = NULL;
        if (list == NULL)
            list = PtrIx;
        else
        {
            PtrIx->next = list;
            list = PtrIx;
        }
        return PtrIx;
    }
    return NULL;
}
//3. РАБОЧИЙ вариант (передача по адресу **lis t, возвращает статус bool)
bool addToHead_3(struct point **list, int x, int y)
{
    struct point *PtrIx = (struct point*) malloc(sizeof(struct point));
    if (PtrIx)
    {
        PtrIx->x = x;
        PtrIx->y = y;
        PtrIx->next = NULL;
        if (*list == NULL)
            *list = PtrIx;
        else
        {
            PtrIx->next = *list;
            *list = PtrIx;
        }
        return true;
    }
    return false;
}
//4. РАБОЧИЙ вариант (передача по адресу **lis t, возвращает указатель на новый узел)
struct point * addToHead_4(struct point **list, int x, int y)
{
    struct point *PtrIx = (struct point*) malloc(sizeof(struct point));
    if (PtrIx)
    {
        PtrIx->x = x;
        PtrIx->y = y;
        PtrIx->next = NULL;
        if (*list == NULL)
            *list = PtrIx;
        else
        {
            PtrIx->next = *list;
            *list = PtrIx;
        }
        return PtrIx;
    }
    return NULL;
}

/* БЛОК 2 */

//1. добавление элемента в хвост списка
struct point * addToTail(struct point **list, int x, int y)
{
    struct point *PtrIx = (struct point*) malloc(sizeof(struct point));
    if (PtrIx)
    {
        PtrIx->x = x;
        PtrIx->y = y;
        PtrIx->next = NULL;
        if (*list == NULL) //список пустой
        {
            *list = PtrIx;
        } else
        {
            //идём до последнего элемента
            struct point *current = *list;
            for (; current->next; current = current->next);
            current->next = PtrIx;
        }
        return PtrIx;
    }
    return NULL;
}
//2. добавление элемента ПОСЛЕ заданного элемента (хх, уу)
struct point * addAfter(struct point **list, int xx, int yy, int newX, int newY)
{
    if (*list == NULL) return NULL;

    //поиск элемента (xx, yy)
    struct point *current = *list; //рабочий указатель
    for (; current && (current->x != xx || current->y != yy); current = current->next);
    //не пустой ли адрес current -> совпадение по коор-там

/* ПОЧЕМУ ТАКОЙ ПОРЯДОК: слева направо условие current сразу вернёт ложь, если в && левая часть ложна,
компилятор, не вычисляя правую часть, безопасно завершает цикл. Если поменять местами, то при current==NULL
программа попытается оьратиться к полю х по нулевому адресу, что приведёт к её падению */

    //если элемент найден, вставляем после него
    if (current != NULL)
    {
        struct point *PtrIx = (struct point*) malloc(sizeof(struct point));
        if (PtrIx)
        {
            PtrIx->x = newX;
            PtrIx->y = newY;
            //строгий порядок связывания:
            PtrIx->next = current->next; //новый ссылается на следующий за current
            current->next = PtrIx;       //current ссылается на новый
            return PtrIx;
        }
    }
    return NULL; //элемент не найден или не хватило памяти
}
/* ЕСЛИ CURRENT НА ПОСЛ МЕСТЕ, PTRIX ДОБАВЛЕН В ХВОСТ КОРРЕКТНО?
да - у посл эл=та списка поле current->next равно NULL. Когда выполняются два шага связывания:
PtrIx->next = current->next - присваивается значение NULL(становится концом списка);
current->next = PtrIx - у элемента, который раньше был самым последним в списке,
теперь записывается адрес нового элемента PtrIx (вместо NULL)
*/

//3. добавление элемента ПЕРЕД заданным элементом (хх, уу)
struct point * addBefore(struct point **list, int xx, int yy, int newX, int newY)
{
    if (*list == NULL) return NULL;

    //особый случай: искомый элемент является головой списка (*list)
    if ((*list)->x == xx && (*list)->y == yy)
    {
        return addToHead_4(list, newX, newY);
    }

    //ищем узел, стоящий ПЕРЕД заданным (проверка координат current->next)
    struct point *current = *list;
    while (current->next != NULL && (current->next->x != xx || current->next->y != yy))
    {
        current = current->next;
    }

    //след узел - искомый
    if (current->next != NULL)
    {
        struct point *PtrIx = (struct point*) malloc(sizeof(struct point));
        if (PtrIx)
        {
            PtrIx->x = newX;
            PtrIx->y = newY;
            PtrIx->next = current->next; //новый указывает на найденный (след)
            current->next = PtrIx;       //предыдущий указывает на новый
            return PtrIx;
        }
    }
    return NULL;
}

//вспомогательная функция очистки памяти
void freeList(struct point **head)
{
    struct point *temp;
    while (*head != NULL)
    {
        temp = *head;
        *head = (*head)->next;
        free(temp);
    }
}

/* БЛОК 3 */

//СТРУКТУРИРУЕМ СПИСОК ИЗ 3 ЭЛ-ОВ И ВЫВОДИМ
int main() {
    struct point *head = NULL; //переменная для хранения головы списка

    //создаём первый узел el_a и делаем его головой
    struct point *el_a = (struct point*)malloc(sizeof(struct point));
    head = el_a;
    el_a->x = 1;
    el_a->y = 2;
    el_a->next = NULL;

    //создаём второй узел el_b
    struct point *el_b = (struct point*)malloc(sizeof(struct point));
    el_b->x = 4;
    el_b->y = 5;
    el_b->next = NULL;

    //создаём третий узел el_c
    struct point *el_c = (struct point*)malloc(sizeof(struct point));
    el_c->x = 3;
    el_c->y = 6;
    el_c->next = NULL;

    //связываем узлы в единую цепочку: el_a -> el_b -> el_c -> NULL
    el_a->next = el_b;
    el_b->next = el_c;

    printf("list of points: \n");
    printList(head);

/* ТЕСТ ДОБАВЛЕНИЯ В КОНЕЦ */

    addToTail(&head, 99, 99);
    printf("\naddToTail(99, 99): \n");
    printList(head);

    freeList(&head); //очистка списка

/* построим список из 10 точек, с координатами 00,11, и т.д, элементы добавляем в хвост. */
    printf("\nPrimer 10 points:\n");
    struct point *ptrIx = NULL, *tailEl = NULL; //рабочая переменная
    addToHead_4(&head, 0, 0); //первый элемент добавляем в голову т.к. список пуст
    ptrIx = head;             //ptrIx всегда смотрит на последний элемент
    //последлвательно добавим точки в хвост
    int ix = 0;
    for (ix = 1; ix < 10; ix++)
    {
        tailEl = (struct point*) malloc(sizeof(struct point));
        if (tailEl)
        {
            tailEl->x = ix;
            tailEl->y = ix;
            tailEl->next = NULL;
            ptrIx->next = tailEl;
            ptrIx = ptrIx->next; //сдвиг указателя на посл эл-т списка
        }
        else
        {
            ix = 111; //выход из цикла по возникшей исключительной ситуации
        }
    }
    if (ix == 111)
    {
        printf("the list has not been built\n");
    }
    else
    {
        printList(head);
    }

/* ТЕСТЫ Вставка ПОСЛЕ и ПЕРЕД заданным элементом */
    //вставляем (77, 77) ПОСЛЕ эл-та (2, 2)
    addAfter(&head, 2, 2, 77, 77);
    printf("\nAdd (77,77) after (2,2):\n");
    printList(head);

    //вставляем (88, 88) ПОСЛЕ посл эл-та (9, 9)
    addAfter(&head, 9, 9, 88, 88);
    printf("\nAdd (88,88) after last (9,9):\n");
    printList(head);

    //вставляем (55, 55) ПЕРЕД эл-том (2, 2)
    addBefore(&head, 2, 2, 55, 55);
    printf("\nAdd (55,55) before (2,2):\n");
    printList(head);

    //вставляем ПЕРЕД головой списка (0, 0)
    addBefore(&head, 0, 0, -1, -1);
    printf("\nAfter add (-1,-1) before head (0,0):\n");
    printList(head);

    freeList(&head);

/* ПРОВЕРКА 4 ФУНКЦИЙ, НАПИСАННЫХ НИЖЕ */

    //тест 1: список НЕ изменится, так как передана копия указателя
    addToHead_1(head, 10, 10);
    printf("\naddToHead_1:\ndon`t work ");
    printList(head);

    //тест 2: работает, только если перезаписать head возвращаемым значением
    head = addToHead_2(head, 20, 20);
    printf("\naddToHead_2:\n");
    printList(head);

    //тест 3: передаём &head, функция сама меняет голову и возвращает true/false
    if (addToHead_3(&head, 30, 30))
    {
        printf("\naddToHead_3:\n");
        printList(head);
    }

    //тест 4: передаём &head, меняет голову и возвращает указатель на созданный элемент
    struct point *newNode = addToHead_4(&head, 40, 40);
    if (newNode != NULL)
    {
        printf("\naddToHead_4 node added (%d,%d):\n", newNode->x, newNode->y);
        printList(head);
    }

    //освобождение всей памяти списка перед выходом
    struct point *temp;
    while (head != NULL)
    {
        temp = head;
        head = head->next;
        free(temp);
    }

    return 0;
}

/* ОТВЕТ НА ВОПРОС: добавление эл-та в список: void addToHead(struct point *list, int x,int y)
неверно, переменная head - обычный указатель (переменная, которая хранит адрес первого узла).
Когда передаём head в функцию как struct point *list, в функцию попадает копия этого адреса.
Нужен двойной указатель, чтобы функция могла изменить сам указатель на голову списка так,
чтобы изменения сохранились снаружи

КАКИЕ ФУНКЦИИ РАБОЧИЕ:
1. нет - указатель head передаётся в функцию по значению, поэтому внутри создаётся лишь локальная
копия list. Когда функция выполняет list = PtrIx;, она меняет эту копию, а настоящая переменная
head указывает на старый первый элемент, происходит утечка памяти

2. да - тоже принимает копию указателя, но возвращает адрес нового узла через return PtrIx
Однако у неё есть серьёзный недостаток: если память закончится и malloc вернёт NULL,
присваивание head = NULL сотрёт адрес старой головы и весь список будет потерян

3. да - принимает адрес самого указателя (&head), поэтому через разыменование *list = PtrIx
напрямую меняет переменную head. Возвращает true при успешном добавлении и false при нехватке памяти

4. да - принимает **list и напрямую обновляет голову списка, в качестве результата
возвращает адрес созданного элемента (или NULL, если память не выделилась)

ОЦЕНКА ВОЗМОЖНОСТЕЙ:
Больше всего возможностей у функции №4 - безопасно меняет голову списка;
Если функция вернула NULL, понятно что malloc не сработал, но исходный список остался в целости;
Сразу даёт доступ к новому узлу;
*/




