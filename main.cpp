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

// ============================================================
struct Node {
    int   value;
    Node* next;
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

    Node* head; // индекс первого элемента списка
    int   size; // Размер списка ( у нас фиксированный)
    int   maxValue; // Максимальное значение ????????

    int   algo;                 // 0 Bubble, 1 Your Method

    int   genMin; // Диапозон минимум  min < max
    int   genMax; // Диапозон максимум min < max
    int   arrayType;

    // Индексы алгоритма
    int   pass; // проход
    Node* iNode;                // внешний индекс  → ЗЕЛЁНЫЙ
    Node* jNode;                // внутренний индекс → ЖЁЛТЫЙ
    Node* minNode;              // для Selection
    int   key;
    bool  innerStarted;

    // Подсветка сравнения
    Node* comparing1;
    Node* comparing2;

    // Управление фазами
    VisPhase phase;             // текущая фаза
    int      blinkLeft;         // сколько тиков мигания осталось

    int   comparisons;
    int   swaps;

    bool  running; // запущен
    bool  finished; // наверное статус остановлен
    int   speedMs; //скорость
};


//Состояние объявляем глобальным
State g;

// ============================================================
//                     Для списка
// ============================================================

//функция создания элемента массива

Node* createNode(int value)
{
    Node* n = new Node;
    n->value = value;
    n->next  = nullptr;
    return n;
}




// Подумайте, почему тут двойной указатель. Напришите ответ в комментариях кода
// Потому что мы берем именно адрес указателя для работы с ним
void clearList(Node** head)
{
    // Проверяем, существует ли список
    if (head == nullptr) return;

    // Удаляем все элементы списка
    while (*head != nullptr)
    {
        struct Node* temp = *head;
        *head = (*head)->next;
        delete temp;
    }

    // Теперь список пуст
    *head = nullptr;


}

//Создание списка из массива
void buildListFromArray(Node** head, int *mas, int size)
{
    //для начала нужно очистить старый если он был
    clearList(head);

    //Перед тем как переводить нужно проверить  mas и size
    if (!mas || size <2) return;
    // После того как проверили, можем теперь переводить массив в лист
    for (int i = 0; i < size; ++i) {
        struct Node *newNode = createNode(mas[i]);
        //  Если нет начала делаем его
        if(*head == nullptr)
        {
            *head = newNode;
        }
        // Иначе двигаемся по списку и создаем связанный список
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
    // создаем массив из уникальных элементов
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

        // Затем немного перемешиваем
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
void resetAlgorithmState()
{
    g.pass         = 0;
    g.iNode        = g.head;
    g.jNode        = nullptr;
    g.minNode      = nullptr;
    g.key          = 0;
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
//    PhaseMove  → показали, куда переехали индексы (зелёный/жёлтый)
//    PhaseBlink → мигаем пару красным
//    PhaseAction→ делаем сравнение/обмен и готовим следующий ход
// ============================================================

void startBlink(Node* a, Node* b)
{
    g.comparing1 = a;
    g.comparing2 = b;
    g.blinkLeft  = 5;          // количество переключений
    g.phase      = PhaseBlink;
}

// -------------------- Bubble --------------------
bool stepBubble()
{
    if (!g.head || g.size < 2) return true;

    // --- PhaseMove: двигаем j ---
    // Если фаза движение
    if (g.phase == PhaseMove) {
        // Если движение не началось
        if (!g.innerStarted) {
            g.jNode = g.head;
            g.innerStarted = true;
            // показали начальное положение j
            return false;
        }
        // Существует текущий и следующий элемент
        if (g.jNode && g.jNode->next) {
            // Готовимся сравнивать текущую пару → запускаем мигание
            startBlink(g.jNode, g.jNode->next);
            return false;
        }

        // Конец прохода
        g.pass++;
        if (g.iNode && g.iNode->next)
            g.iNode = g.iNode->next;
        g.innerStarted = false;
        g.jNode = nullptr;
        g.comparing1 = g.comparing2 = nullptr;

        if (g.pass >= g.size - 1)
            return true;

        g.phase = PhaseMove;
        return false;
    }

    // --- PhaseBlink обрабатывается в onTimer (просто мигаем) ---

    // --- PhaseAction: реальное сравнение ---
    // если фаза сравнения
    if (g.phase == PhaseAction) {
        g.comparing1 = g.jNode; // Выбираем два элемента которые сравниваем
        g.comparing2 = g.jNode->next;
        g.comparisons++;
        // Тут мы меняем именно значения в ячейках
        if (g.jNode->value > g.jNode->next->value) {
            std::swap(g.jNode->value, g.jNode->next->value);
            g.swaps++;
        }

        // Сдвигаем j дальше
        g.jNode = g.jNode->next;
        g.comparing1 = g.comparing2 = nullptr;
        g.phase = PhaseMove;       // следующий тик покажет новое положение j
        return false;
    }

    return false;
}

// -------------------- Сортировка выбором -----------------
// -------------------- Selection Sort --------------------

bool SelectionSort()
{
    if (!g.head || g.size < 2)
        return true;

    // ===== PHASE MOVE =====
    if (g.phase == PhaseMove)
    {
        // Начинаем новый проход
        if (!g.innerStarted)
        {
            // Если iNode отсутствует — сортировка закончена
            if (!g.iNode)
                return true;

            // Если остался последний элемент
            if (!g.iNode->next)
                return true;

            // Считаем текущий элемент минимальным
            g.minNode = g.iNode;

            // Внутренний индекс начинает движение
            g.jNode = g.iNode->next;

            g.innerStarted = true;

            // Убираем красную подсветку
            g.comparing1 = nullptr;
            g.comparing2 = nullptr;

            // Остаёмся в PhaseMove:
            // сначала показываем жёлтый jNode
            return false;
        }

        // Индексы уже стоят на нужных элементах.
        // Теперь запускаем красное мигание.
        if (g.jNode)
        {
            startBlink(g.jNode, g.minNode);
            return false;
        }
    }

    // ===== PHASE ACTION =====
    if (g.phase == PhaseAction)
    {
        if (!g.jNode || !g.minNode)
            return false;

        // Считаем сравнение
        g.comparisons++;

        // Проверяем, найден ли новый минимум
        if (g.jNode->value < g.minNode->value)
        {
            g.minNode = g.jNode;
        }

        // Переходим к следующему элементу
        g.jNode = g.jNode->next;

        // Если элементы для проверки ещё остались
        if (g.jNode)
        {
            // Убираем красную подсветку.
            // На следующем тике jNode будет жёлтым.
            g.comparing1 = nullptr;
            g.comparing2 = nullptr;
            g.phase = PhaseMove;

            return false;
        }

        // ===== КОНЕЦ ПРОХОДА =====

        // Меняем найденный минимум с текущей позицией
        if (g.minNode != g.iNode)
        {
            std::swap(g.iNode->value, g.minNode->value);
            g.swaps++;
        }

        // Переходим к следующей позиции
        g.iNode = g.iNode->next;

        // Подготавливаем следующий проход
        g.pass++;
        g.innerStarted = false;

        g.jNode = nullptr;
        g.minNode = nullptr;

        g.comparing1 = nullptr;
        g.comparing2 = nullptr;

        g.phase = PhaseMove;

        // Если остался только один элемент
        if (!g.iNode || !g.iNode->next)
            return true;

        return false;
    }

    return false;
}


void drawBars(QPainter &p, int w, int h)
{
    p.fillRect(0, 0, w, h, QColor(24, 24, 30)); // Рисуем задний фон (темно серый)
    //Проверка то что есть ссылка на первый указатель и размер списка не равен 0
    if (!g.head || g.size == 0) return;

    int gap = 3; // растояние между столбами
    int barW = (w - 24) / g.size - gap;
    if (barW < 6) barW = 6;

    int maxH = h - 52; // отступ от верха делаем (высота столбцов)
    int x = 12;

    bool blinkOn = (g.blinkLeft % 2 == 1); //
    // Пока у node!= null мы идем по списку
    for (Node* node = g.head; node; node = node->next) {
        int barH = (node->value * maxH) / g.maxValue;
        if (barH < 4) barH = 4;
        int y = h - barH - 32;

        QColor color(55, 140, 210);   // обычный

        // Жёлтый — внутренний индекс j
        if (node == g.jNode)
            color = QColor(240, 190, 40);

        // Зелёный — внешний индекс i (приоритет выше)
        if (node == g.iNode)
            color = QColor(45, 185, 85);

        // Красный — сравнение / мигание (самый высокий приоритет)
        if (node == g.comparing1 || node == g.comparing2) {
            if (g.phase == PhaseBlink && g.blinkLeft > 0)
                color = blinkOn ? QColor(255, 65, 65) : QColor(90, 30, 30);
            else
                color = QColor(230, 60, 60);
        }

        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, y, barW, barH, 4, 4);

        // значение
        p.setPen(QColor(220, 220, 220));
        p.setFont(QFont("Segoe UI", 9));
        p.drawText(x - 1, h - 24, barW + 2, 18,
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(node->value));

        x += barW + gap;
    }

    // Легенда
    p.setPen(QColor(160, 160, 160));
    p.setFont(QFont("Segoe UI", 10));
    p.drawText(12, 18, "Зелёный = i (внешний)    Жёлтый = j (внутренний)    Красный + мигание = сравнение");
}

// ============================================================
//                    Здесь виджеты. Нужны нам для организации визуального интерфейса. Это Классы.
// ============================================================

class Canvas : public QWidget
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
    void onTimer()
    {
        if (!g.running || g.finished) return;

        // ----- Фаза мигания -----
        if (g.phase == PhaseBlink) {
            if (g.blinkLeft > 0) {
                g.blinkLeft--;
                canvas->update();
                return;
            }
            // Мигание закончилось → переходим к действию
            g.phase = PhaseAction;
            // сразу выполняем действие в этом же тике
        }

        // ----- Движение индексов или действие -----
        bool done = false;

        // Разберитесь, как работает оператор switch!!!!!!!

        switch (g.algo) {
        case 0: done = stepBubble();     break;
        case 1: done = SelectionSort();  break;
        }

        updateStats();
        canvas->update();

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
        const char* names[] = {"Bubble", "Selection"};

        statsLabel->setText(
            QString("[%1]   Сравнений: %2    Обменов: %3    Элементов: %4")
                .arg(names[g.algo])
                .arg(g.comparisons)
                .arg(g.swaps)
                .arg(g.size));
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

    MainWindow w;
    w.show();

    return app.exec();
}

#include "main.moc"
