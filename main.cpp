/*
 * Визуализация сортировок — Qt 5.15
 * Односвязный список
 *
 * Наглядный сценарий:
 *   1. Индексы двигаются (зелёный = i, жёлтый = j)
 *   2. После перемещения — мигание (красные)
 *   3. Затем сравнение / обмен
 *   4. Индекс продолжает движение
 */
#include <stdlib.h>
#include <QApplication>
#include <QWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QPainter>
#include <QPaintEvent>
#include <QRandomGenerator>
#include <algorithm>
#include <vector>


// Узел односвязного списка
struct Node {
    int   value;// Само число, которое хранится в элементе (высота столбика)
    Node* next;// Указатель на следующий узел в цепочке (если nullptr — это конец списка)
};

// Фазы визуализации одного шага
enum VisPhase {
    PhaseMove,      // индекс(ы) только что переместились
    PhaseBlink,     // мигаем сравниваемые элементы
    PhaseAction     // выполняем сравнение / обмен
};

// ============================================================

//Структура которя описывает текущее состояние шага. Посмотрите на параметры. Можно модифицировать
struct State {

    Node* head; // Указатель на первый элемент (голову) списка
    int   size; // Размер списка ( у нас фиксированный 16)
    int   maxValue; // Максимальное значение (нужно для масштабирования графики! Чтобы самый большой столбик
    // занял ровно 100% доступной высоты окна, а остальные пропорционально от него.)

    int   algo; // 0 Bubble, 1 Selection

    int   genMin; // Нижняя граница случайных чисел
    int   genMax; // Верхняя граница случайных чисел
    int   arrayType; // Тип генерации: 0-случайный, 1-обратный, 2-почти отсорт., 3-мало уникальных

    // Индексы алгоритма
    int   pass; // проход
    Node* iNode; // внешний индекс  → ЗЕЛЁНЫЙ
    Node* jNode; // внутренний индекс → ЖЁЛТЫЙ
    Node* maxNode; // текущ макс для сорт выбором
    //int   key; - для сорт вставками
    bool  innerStarted;

    // Подсветка сравнения
    Node* comparing1;
    Node* comparing2;

    // Управление фазами
    VisPhase phase; // текущая фаза
    int   blinkLeft; // сколько тиков мигания осталось

    int   comparisons; // количество сравнений
    int   swaps; // количество обменов

    bool  running; // запущена ли сорт
    bool  finished; // завершена ли сорт
    int   speedMs; //скорость
};


//Состояние объявляем глобальным
State g;

// ============================================================
//                     Для списка
// ============================================================

// новый узел
Node* createNode(int value)
{
    Node* n = new Node;
    n->value = value;
    n->next  = nullptr;
    return n;
}

// Почему тут двойной указатель?
// Чтобы изменить сам оригинал указателя g.hea d (обнулить его),
// а не его локальную копию внутри функции
void clearList(Node** head)
{
    // Проверяем, существует ли список
    if (head == nullptr) return;

    // пока список не опустел
    while (*head != nullptr)
    {
        struct Node* temp = *head; // Запоминаем адрес текущ первого узла
        *head = (*head)->next; // Сдвигаем голову списка на второй узел
        delete temp; // Освобождаем память бывшего первого узла
    }
    // Теперь список пуст
    *head = nullptr;
}

//Создание списка из массива
void buildListFromArray(Node** head, int *mas, int size)
{
    //для начала нужно очистить старый если он был
    clearList(head);

    //Если массива нет или элементов меньше 2 — выходим
    if (!mas || size <2) return;
    // После того как проверили, можем теперь переводить массив в список
    for (int i = 0; i < size; ++i) {
        struct Node *newNode = createNode(mas[i]); //создаём узел под число
        //Если это самый первый элемент — он становится головой списка
        if(*head == nullptr)
        {
            *head = newNode;
        }
        // Иначе двигаемся по списку до конца
        else
        {
            struct Node *p = *head;
            while (p->next != nullptr)
            {
                p = p->next;

            }
            p->next = newNode;
        }
    }
}
// Ищет максимальное число в списке
//(нужно для расчёта высоты столбиков при рисовании)
int findMax(Node* head)
{
    if (!head) return 1;
    int m = head->value;
    for (Node* p = head->next; p; p = p->next)
        if (p->value > m) m = p->value;
    return m;
}

// ============================================================
//                     Генерация данных. Тут используем вашу функцию по генерации данных
// ============================================================

int * crateArray(int size, int minVal, int maxVal, int type)
{
    // выделяем память для массива
    int *arr = (int*) malloc(size * sizeof(int));
    // проверяем выделилась ли память
    if (arr == NULL)
        return NULL;
    // заполняем случайными числами
    for (int i = 0; i < size; i++)
    {
        arr[i] = minVal + rand() % (maxVal - minVal + 1);
    }

    switch (type)
    {
    case 0:
        // Случайный массив
        break;

    case 1:
        // Обратный порядок
        for (int i = 0; i < size - 1; i++)
        {
            for (int j = 0; j < size - 1 - i; j++)
            {
                if (arr[j] < arr[j + 1])
                {
                    int temp = arr[j];
                    arr[j] = arr[j + 1];
                    arr[j + 1] = temp;
                }
            }
        }
        break;

    case 2:
        // Почти отсортированный массив

        // Сначала сортируем по возрастанию
        for (int i = 0; i < size - 1; i++)
        {
            for (int j = 0; j < size - 1 - i; j++)
            {
                if (arr[j] > arr[j + 1])
                {
                    int temp = arr[j];
                    arr[j] = arr[j + 1];
                    arr[j + 1] = temp;
                }
            }
        }

        // добавляем пару случ обменов
        for (int i = 0; i < size / 4; i++)
        {
            int a = rand() % size;
            int b = rand() % size;

            int temp = arr[a];
            arr[a] = arr[b];
            arr[b] = temp;
        }
        break;

    case 3:
        // Мало уникальных элементов
        for (int i = 0; i < size; i++)
        {
            int limit = maxVal - minVal + 1;

            if (limit > 4)
                limit = 4;

            arr[i] = minVal + rand() % limit;
        }
        break;
    }

    return arr;
}

//!!!!Нужно сгенерировать данные , что бы увидеть результат!!!
void generateNewData()
{
    //Тут задается общее количество переменных. и генерируются данные
    const int SIZE = 16;
    int *arr = crateArray(SIZE, g.genMin, g.genMax, g.arrayType);
    buildListFromArray(&(g.head), arr, SIZE );
    //Инициализация состояния g
    g.size     = SIZE;
    g.maxValue = findMax(g.head);
    if (g.maxValue < 1) g.maxValue = 1;
}

// ============================================================
// Сбрасывает все счётчики, цвета и указатели перед началом новой сортировки
void resetAlgorithmState()
{
    g.pass         = 0;
    g.iNode        = g.head;
    if (g.algo == 1 && g.head) {
        // Для сорт выбором ставим зелёный iNode в самый конец списка
        while (g.iNode->next != nullptr) {
            g.iNode = g.iNode->next;
        }
    }
    g.jNode        = nullptr;
    g.maxNode      = nullptr;
    //g.key          = 0;
    g.innerStarted = false;

    g.comparing1   = nullptr;
    g.comparing2   = nullptr;

    g.phase        = PhaseMove;
    g.blinkLeft    = 0;

    g.comparisons  = 0;
    g.swaps        = 0;

    g.running      = false;
    g.finished     = false;
}

// ============================================================
//          ПОШАГОВЫЕ АЛГОРИТМЫ С ФАЗАМИ ВИЗУАЛИЗАЦИИ
//
//  Типичный цикл одного сравнения:
//  PhaseMove  → показали, куда переехали индексы (зелёный/жёлтый)
//  PhaseBlink → мигаем пару красным
//  PhaseAction→ делаем сравнение/обмен и готовим следующий ход
// ============================================================

void startBlink(Node* a, Node* b) // режим мигания
{
    g.comparing1 = a;
    g.comparing2 = b;
    g.blinkLeft  = 5;          // 5 тиков таймера
    g.phase      = PhaseBlink;
}

// -------------------- Bubble Sort --------------------
bool stepBubble()
{
    if (!g.head || g.size < 2) return true;

    // PhaseMove: двигаем j
    if (g.phase == PhaseMove) {
        // Если движение не началось
        if (!g.innerStarted) {
            g.jNode = g.head; // жёлтый бигунок в начало
            g.innerStarted = true;
            // показали начальное положение j
            return false;
        }
        // Существует текущий и следующий элемент
        if (g.jNode && g.jNode->next) {
            // Готовимся сравнивать текущую пару → запускаем красное мигание
            startBlink(g.jNode, g.jNode->next);
            return false;
        }

        // jNode дошёл до конца списка
        g.pass++;
        if (g.iNode && g.iNode->next)
            g.iNode = g.iNode->next;  //сдвигаем зелёный
        g.innerStarted = false;
        g.jNode = nullptr;
        g.comparing1 = g.comparing2 = nullptr;

        if (g.pass >= g.size - 1) // Сделали N-1 проходов — список отсортирован
            return true;

        g.phase = PhaseMove;
        return false;
    }
    //PhaseBlink обрабатывается в onTimer (просто мигаем)

    // PhaseAction: реальное сравнение
    if (g.phase == PhaseAction) {
        g.comparing1 = g.jNode; // Выбираем два элемента которые сравниваем
        g.comparing2 = g.jNode->next;
        g.comparisons++; //счётчик сравнений
        // меняем местами значения в ячейках
        if (g.jNode->value > g.jNode->next->value) {
            std::swap(g.jNode->value, g.jNode->next->value);
            g.swaps++; // счётчик обменов
        }

        // Сдвигаем жёлтый бигунок
        g.jNode = g.jNode->next;
        g.comparing1 = g.comparing2 = nullptr;
        g.phase = PhaseMove;       // следующий тик покажет новое положение j
        return false;
    }

    return false;
}

// -------------------- Selection Sort --------------------

bool SelectionSort()
{
    // Защита от пустого списка или списка из 1 элемента (аналог n < 2)
    if (!g.head || g.size < 2)
        return true;

    // PHASE MOVE
    if (g.phase == PhaseMove)
    {
        // Начинаем новый проход
        if (!g.innerStarted)
        {
            // Если зелёный iNode дошёл до головы списка — всё отсортировано
            if (!g.iNode || g.iNode == g.head)
                return true;

            g.maxNode = g.head; // первый элемент макс
            g.jNode = g.head->next; // Внутh индекс начинает со второго элемента
            g.innerStarted = true;

            // Убираем красную подсветку
            g.comparing1 = g.comparing2 = nullptr;
            // Показываем начальные позиции указателей (зелёный maxNode и жёлтый jNode)
            return false;
        }

        // Пока бегунок не дошёл до отсортированной границы
        if (g.jNode && g.jNode != g.iNode->next)
        {
            // Запускаем красное мигание сравнения
            startBlink(g.jNode, g.maxNode);
            return false;
        }
    }

    // PHASE ACTION
    if (g.phase == PhaseAction)
    {
        if (!g.jNode || !g.maxNode)
            return false;

        g.comparisons++; // счётчик сравнений

        // Проверяем, найден ли новый максимум
        if (g.jNode->value > g.maxNode->value)
        {
            g.maxNode = g.jNode;
        }

        // Переходим к следующему элементу
        g.jNode = g.jNode->next;
        // Если мы ещё не дошли до границы отсортированной части
        if (g.jNode && g.jNode != g.iNode->next)
        {
            g.comparing1 = nullptr;
            g.comparing2 = nullptr;
            g.phase = PhaseMove;
            return false;
        }
        // ===== КОНЕЦ ПРОХОДА: меняем максимум с зелёным iNode =====
        if (g.maxNode != g.iNode)
        {
            std::swap(g.maxNode->value, g.iNode->value);
            g.swaps++;
        }

        // Сдвигаем зелёный iNode на один шаг ВЛЕВО (ищем узел перед текущим iNode)
        Node* prevLast = g.head;
        while (prevLast->next != g.iNode)
        {
            prevLast = prevLast->next;
        }
        g.iNode = prevLast;
        // Подготавливаем следующий проход
        g.pass++;
        g.innerStarted = false;
        g.jNode = nullptr;
        g.maxNode = nullptr;
        g.comparing1 = nullptr;
        g.comparing2 = nullptr;
        g.phase = PhaseMove;
        // Если граница достигла головы списка — сортировка завершена
        if (g.iNode == g.head)
            return true;
        return false;
    }
    return false;
}

// ОТРИСОВКА
void drawBars(QPainter &p, int w, int h)
{
    p.fillRect(0, 0, w, h, QColor(24, 24, 30)); // Рисуем задний фон (темно серый)
    //Проверка то что есть ссылка на первый указатель и размер списка не равен 0
    if (!g.head || g.size == 0) return;

    int gap = 3; // растояние между столбами (3 px)
    int barW = (w - 24) / g.size - gap; // ширина столбика
    if (barW < 6) barW = 6;

    int maxH = h - 52; // макс высота столбиков (отступы сверху и снизу для текста)
    int x = 12; // начальная коорд слева

    //нечёт (5, 3, 1) — яркий красный, чётн (4, 2) — тёмно-красный
    bool blinkOn = (g.blinkLeft % 2 == 1); //
    // идем по списку
    for (Node* node = g.head; node; node = node->next) {
        // Пропорционально вычисляем высоту столбика в пикселях
        int barH = (node->value * maxH) / g.maxValue;
        if (barH < 4) barH = 4;
        int y = h - barH - 32; // Координата верхнего края столбика

        //цвет столбиков по приоритету
        QColor color(55, 140, 210);   // обычный (синий)

        // Жёлтый — внутренний индекс j
        if (node == g.jNode)
            color = QColor(240, 190, 40);

        // Зелёный — внешний индекс i (приоритет выше)
        if (node == g.iNode)
            color = QColor(45, 185, 85);

        // Красный — сравнение / мигание (самый высокий приоритет)
        if (node == g.comparing1 || node == g.comparing2) {
            if (g.phase == PhaseBlink && g.blinkLeft > 0)
                // мигание
                color = blinkOn ? QColor(255, 65, 65) : QColor(90, 30, 30);
            else
                color = QColor(230, 60, 60);
        }
        // столбик
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, y, barW, barH, 4, 4);

        // значение
        p.setPen(QColor(220, 220, 220));
        p.setFont(QFont("Segoe UI", 9));
        p.drawText(x - 1, h - 24, barW + 2, 18,
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(node->value));

        x += barW + gap; // сдвиг коорд для след столбика
    }

    // Легенда
    p.setPen(QColor(160, 160, 160));
    p.setFont(QFont("Segoe UI", 10));
    p.drawText(12, 18, "Зелёный = i (внешний)    Жёлтый = j (внутренний)    Красный + мигание = сравнение");
}

// =============================================================================
// Здесь виджеты. Нужны нам для организации визуального интерфейса. Это Классы.
// =============================================================================

class Canvas : public QWidget // холст
{
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(330);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        drawBars(p, width(), height());
    }
};

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    //Создаем окно
    MainWindow(QWidget *parent = nullptr) : QWidget(parent)
    {
        setWindowTitle("Визуализация сортировок — наглядные индексы (Qt 5.15)");
        resize(960, 660);

        comboAlgo = new QComboBox;
        comboAlgo->addItem("Bubble Sort");
        comboAlgo->addItem("Selection sort");



        comboType = new QComboBox;
        comboType->addItem("Случайный");
        comboType->addItem("Обратный порядок");
        comboType->addItem("Почти отсортированный");
        comboType->addItem("Мало уникальных");

        spinMin = new QSpinBox;
        spinMin->setRange(1, 999);
        spinMin->setValue(5);
        spinMin->setPrefix("от ");

        spinMax = new QSpinBox;
        spinMax->setRange(1, 999);
        spinMax->setValue(99);
        spinMax->setPrefix("до ");

        btnGenerate = new QPushButton("Сгенерировать");

        sliderSpeed = new QSlider(Qt::Horizontal);
        sliderSpeed->setRange(50, 800);
        sliderSpeed->setValue(220);
        sliderSpeed->setMinimumWidth(150);
        lblSpeed = new QLabel("220 мс");

        btnStart = new QPushButton("Старт");
        btnPause = new QPushButton("Пауза");
        btnReset = new QPushButton("Сброс");

        statsLabel = new QLabel;
        statsLabel->setStyleSheet("font-size: 14px; color: #FF; padding: 4px;");

        canvas = new Canvas;

        QHBoxLayout *row1 = new QHBoxLayout;
        row1->addWidget(new QLabel("Алгоритм:"));
        row1->addWidget(comboAlgo);
        row1->addSpacing(12);
        row1->addWidget(new QLabel("Тип:"));
        row1->addWidget(comboType);
        row1->addSpacing(8);
        row1->addWidget(spinMin);
        row1->addWidget(spinMax);
        row1->addWidget(btnGenerate);
        row1->addStretch();

        QHBoxLayout *row2 = new QHBoxLayout;
        row2->addWidget(new QLabel("Скорость:"));
        row2->addWidget(sliderSpeed);
        row2->addWidget(lblSpeed);
        row2->addSpacing(20);
        row2->addWidget(btnStart);
        row2->addWidget(btnPause);
        row2->addWidget(btnReset);
        row2->addStretch();

        QVBoxLayout *mainLay = new QVBoxLayout(this);
        mainLay->addLayout(row1);
        mainLay->addLayout(row2);
        mainLay->addWidget(statsLabel);
        mainLay->addWidget(canvas, 1);

        timer = new QTimer(this);

        connect(timer, &QTimer::timeout, this, &MainWindow::onTimer);

        connect(btnStart,    &QPushButton::clicked, this, &MainWindow::onStart);
        connect(btnPause,    &QPushButton::clicked, this, &MainWindow::onPause);
        connect(btnReset,    &QPushButton::clicked, this, &MainWindow::onReset);
        connect(btnGenerate, &QPushButton::clicked, this, &MainWindow::onGenerate);
        connect(comboAlgo,   QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onAlgoChanged);
        connect(sliderSpeed, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

        g.head = nullptr;
        g.genMin = 5;
        g.genMax = 99;
        g.arrayType = 0;
        g.speedMs = 220;
        g.algo = 0;

        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
    }

    ~MainWindow() { clearList(&(g.head)); }

private slots:
    void onTimer() // срабатывает каждые speedMs миллисекунд
    {
        if (!g.running || g.finished) return;

        // Фаза мигания
        if (g.phase == PhaseBlink) {
            if (g.blinkLeft > 0) {
                g.blinkLeft--; // уменьшаем счётчик мигания
                canvas->update(); // перерисовываем экран
                return; // Выходим — пока не отмигаем 5 раз, дальше не идём
            }
            // Мигание закончилось → переходим к действию
            g.phase = PhaseAction;
            // сразу выполняем действие в этом же тике
        }

        // Движение индексов или действие
        bool done = false;

        // Разберитесь, как работает оператор switch!!!!!!!
        // switch проверяет значение переменной g.algo (индекс выбранного пункта
        // в выпадающем списке comboAlgo). Если g.algo == 0, выполняется ветка case 0 (Пузырёк),
        // если 1 — ветка case 1 (Выбор). Оператор break обязателен, чтобы выполнение
        // не "провалилось" из одного case в другой.
        switch (g.algo) {
        case 0: done = stepBubble();     break;
        case 1: done = SelectionSort();  break;
        }

        updateStats(); // Обновляем цифры сравнений и обменов в тексте
        canvas->update(); // Перерисовываем столбики
        // проверка на завершение
        if (done) {
            g.finished = true;
            g.running  = false;
            timer->stop();
            btnStart->setText("Старт");
            statsLabel->setText(statsLabel->text() + "   Готово");
        }
    }

    void onStart()
    {
        if (g.finished) {
            resetAlgorithmState();
            canvas->update();
        }
        g.running  = true;
        g.finished = false;
        timer->start(g.speedMs);
        btnStart->setText("Идёт...");
    }

    void onPause()
    {
        if (!g.running) return;
        g.running = false;
        timer->stop();
        btnStart->setText("Старт");
    }

    void onReset()
    {
        timer->stop();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onGenerate()
    {
        timer->stop();
        g.genMin    = spinMin->value();
        g.genMax    = spinMax->value();
        g.arrayType = comboType->currentIndex();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт");
    }

    void onAlgoChanged(int index)
    {
        g.algo = index;
        onReset();
    }

    void onSpeedChanged(int value)
    {
        g.speedMs = value;
        lblSpeed->setText(QString("%1 мс").arg(value));
        if (g.running)
            timer->setInterval(value);
    }

private:
    //Обновление статуса
    void updateStats()
    {
        // что здесь объявляем????
        // локальный  массив строк (указателей на  символы const char*), который сопоставляет
        // числовой индекс алгоритма g.algo (0 или 1) с его текстовым названием.
        const char* names[] = {"Bubble", "Selection"};

        statsLabel->setText(
            QString("[%1]   Сравнений: %2    Обменов: %3    Элементов: %4")
                .arg(names[g.algo]) // Подставляем название алгоритма вместо %1
                .arg(g.comparisons) // Вместо %2
                .arg(g.swaps)       // Вместо %3
                .arg(g.size));      // Вместо %4
    }

    //Объявляем указатели на виджеты
    QComboBox   *comboAlgo;
    QComboBox   *comboType;
    QSpinBox    *spinMin;
    QSpinBox    *spinMax;
    QPushButton *btnGenerate;
    QSlider     *sliderSpeed;
    QLabel      *lblSpeed;
    QPushButton *btnStart;
    QPushButton *btnPause;
    QPushButton *btnReset;
    QLabel      *statsLabel;
    Canvas      *canvas;
    QTimer      *timer;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    MainWindow w; // Создаём главное окно
    w.show();

    return app.exec(); // Запускаем бесконечный цикл обработки событий (кликов, таймера, перерисовки)
}

#include "main.moc"
