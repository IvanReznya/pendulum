#pragma once
#include "app_support.h"
#include "geometry/pendulum.h"
#include <QComboBox>
#include <QSignalBlocker>
struct Frame {
    geometry::PendulumState a, b;
};
class PendulumCanvas : public QWidget {
  public:
    const std::vector<Frame> *history = nullptr;
    int cursor = 0, active = 0, drag = -1;
    bool trace = true;
    std::function<void(int, QPointF)> edit;
    std::function<void()> finish;
    QPointF origin() const {
        return {width() / 2., height() * 0.36};
    }
    double scale() const {
        return std::min(width() * 0.22, height() * 0.26);
    }
    QPointF screen(geometry::Point p) const {
        return origin() + geometry_qt::toQPointF(p) * scale();
    }

  protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton || !history || history->empty())
            return;
        auto state = active == 0 ? (*history)[size_t(cursor)].a : (*history)[size_t(cursor)].b;
        auto positions = geometry::pendulumPositions(state);
        double best = 28;
        drag = -1;
        for (int i = 0; i < 2; ++i) {
            double distance = QLineF(mousePosition(e), screen(positions[i])).length();
            if (distance < best) {
                best = distance;
                drag = i;
            }
        }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (drag < 0 || !(e->buttons() & Qt::LeftButton) || !edit)
            return;
        auto p = (mousePosition(e) - origin()) / scale();
        edit(drag, p);
        update();
    }
    void mouseReleaseEvent(QMouseEvent *) override {
        if (drag >= 0 && finish)
            finish();
        drag = -1;
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        canvasBackground(p, rect());
        p.setPen(QColor("#475569"));
        p.drawText(16, 26, "A — синий, B — оранжевый • выберите маятник и перетащите груз");
        if (!history || history->empty())
            return;
        int index = std::clamp(cursor, 0, int(history->size()) - 1);
        for (int which = 0; which < 2; ++which) {
            QColor color = which == 0 ? QColor("#2563eb") : QColor("#ea580c");
            if (trace) {
                QPolygonF path;
                int start = std::max(0, index - 10000);
                int stride = std::max(1, (index - start) / 1500);
                for (int i = start; i <= index; i += stride) {
                    const auto &frame = (*history)[size_t(i)];
                    path << screen(geometry::pendulumPositions(which == 0 ? frame.a : frame.b)[1]);
                }
                color.setAlpha(100);
                p.setPen(QPen(color, 1.3));
                p.setBrush(Qt::NoBrush);
                p.drawPolyline(path);
                color.setAlpha(255);
            }
            auto positions = geometry::pendulumPositions(which == 0 ? (*history)[size_t(index)].a
                                                                    : (*history)[size_t(index)].b);
            p.setPen(QPen(color, which == active ? 3.5 : 2));
            p.drawLine(origin(), screen(positions[0]));
            p.drawLine(screen(positions[0]), screen(positions[1]));
            p.setBrush(color);
            p.drawEllipse(screen(positions[0]), 8, 8);
            p.drawEllipse(screen(positions[1]), 10, 10);
            p.drawText(screen(positions[1]) + QPointF(12, which == 0 ? -10 : 17),
                       which == 0 ? "A₂" : "B₂");
        }
        p.setBrush(QColor("#0f172a"));
        p.setPen(Qt::NoPen);
        p.drawEllipse(origin(), 5, 5);
    }
};
class ChaosGraph : public QWidget {
  public:
    const std::vector<double> *distances = nullptr;
    int cursor = 0;
    double dt = 0.002;
    explicit ChaosGraph(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(170);
    }

  protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#ffffff"));
        p.setRenderHint(QPainter::Antialiasing);
        QRectF area(65, 25, std::max(1, width() - 85), std::max(1, height() - 65));
        p.setPen(QColor("#64748b"));
        p.drawText(10, 16, "Расхождение |B₂ − A₂|, м");
        p.drawRect(area);
        if (!distances || distances->empty())
            return;
        // Показываем только уже воспроизведённые отсчёты; будущие значения
        // не участвуют ни в линии, ни в выборе вертикального масштаба.
        size_t last = size_t(std::clamp(cursor, 0, int(distances->size()) - 1));
        double maximum =
            std::max(1e-8, *std::max_element(distances->begin(), distances->begin() + last + 1));
        QPolygonF path;
        size_t stride = std::max(size_t(1), last / 1500);
        for (size_t i = 0; i <= last; i += stride)
            path << QPointF(area.left() + area.width() * double(i) /
                                              std::max(size_t(1), distances->size() - 1),
                            area.bottom() - area.height() * (*distances)[i] / maximum);
        // Последняя точка всегда совпадает с текущим временем, даже при прореживании.
        QPointF endpoint(area.left() + area.width() * double(last) /
                                           std::max(size_t(1), distances->size() - 1),
                         area.bottom() - area.height() * (*distances)[last] / maximum);
        if (last % stride != 0)
            path << endpoint;
        p.setPen(QPen(QColor("#7c3aed"), 1.5));
        p.drawPolyline(path);
        p.setBrush(QColor("#7c3aed"));
        p.drawEllipse(endpoint, 2, 2);
        double x = endpoint.x();
        p.setPen(QPen(QColor("#dc2626"), 1));
        p.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        p.setPen(QColor("#475569"));
        p.drawText(QRectF(0, area.top() - 5, 60, 22), Qt::AlignRight,
                   QString::number(maximum, 'g', 3));
        p.drawText(QPointF(area.left(), area.bottom() + 20), "0 с");
        p.drawText(QPointF(area.right() - 70, area.bottom() + 20),
                   QString("%1 с").arg((distances->size() - 1) * dt, 0, 'f', 0));
    }
};
class TaskWindow : public QMainWindow {
  public:
    static constexpr double dt = 0.002;
    geometry::PendulumState initialA{2.0943951023931953, 0, -0.17453292519943295, 0}, initialB{};
    std::vector<Frame> history;
    std::vector<double> distances;
    PendulumCanvas *canvas = new PendulumCanvas;
    ChaosGraph *graph = new ChaosGraph;
    QTimer timer;
    QSlider *timeline = new QSlider(Qt::Horizontal);
    QPushButton *play = nullptr;
    QDoubleSpinBox *perturbation = new QDoubleSpinBox;
    QSpinBox *duration = new QSpinBox;
    QComboBox *active = new QComboBox;
    QLabel *info = new QLabel;
    int cursor = 0;
    TaskWindow() {
        QVBoxLayout *controls;
        auto *view = new QWidget;
        auto *left = new QVBoxLayout(view);
        left->setContentsMargins(0, 0, 0, 0);
        left->addWidget(canvas, 1);
        left->addWidget(graph);
        left->addWidget(timeline);
        canvas->setMinimumHeight(390);
        setupWindow(*this, "Двойной маятник и хаос", view, controls);
        auto *hint = new QLabel("Два маятника с близкими начальными условиями.\nДлины и массы "
                                "равны 1; g = 9.81.\nФизика: уравнения Лагранжа, шаг RK4 0.002 "
                                "с.\n\nПауза → выбрать A/B → перетащить груз. Это задаёт новое "
                                "начальное положение с нулевой скоростью и пересчитывает запись.");
        hint->setWordWrap(true);
        controls->addWidget(hint);
        active->addItems({"Редактировать маятник A", "Редактировать маятник B"});
        controls->addWidget(active);
        connect(active, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int index) {
                    canvas->active = index;
                    canvas->update();
                });
        controls->addWidget(new QLabel("Начальное отличие θ₂, радиан"));
        perturbation->setDecimals(8);
        perturbation->setRange(0.00000001, 0.1);
        perturbation->setSingleStep(0.0001);
        perturbation->setValue(0.0001);
        controls->addWidget(perturbation);
        addButton(controls, "B = A + малое возмущение", [this]() {
            initialB = initialA;
            initialB[2] += perturbation->value();
            rebuild();
        });
        controls->addWidget(new QLabel("Длительность записи, секунд"));
        duration->setRange(10, 120);
        duration->setValue(60);
        controls->addWidget(duration);
        connect(duration, QOverload<int>::of(&QSpinBox::valueChanged), this,
                [this]() { rebuild(); });
        play = addButton(controls, "Воспроизвести", [this]() {
            if (timer.isActive())
                pause();
            else {
                if (cursor + 1 >= int(history.size()))
                    setCursor(0);
                timer.start(16);
                play->setText("Пауза");
            }
        });
        addButton(controls, "В начало", [this]() {
            pause();
            setCursor(0);
        });
        addButton(controls, "Пример хаоса / сброс", [this]() {
            initialA = {2.0943951023931953, 0, -0.17453292519943295, 0};
            initialB = initialA;
            initialB[2] += perturbation->value();
            rebuild();
        });
        auto *trace = new QCheckBox("След нижних грузов (последние 20 с)");
        trace->setChecked(true);
        controls->addWidget(trace);
        connect(trace, &QCheckBox::toggled, this, [this](bool enabled) {
            canvas->trace = enabled;
            canvas->update();
        });
        info->setWordWrap(true);
        controls->addWidget(info);
        controls->addStretch();
        timeline->setTracking(true);
        connect(timeline, &QSlider::valueChanged, this, [this](int index) {
            pause();
            setCursor(index);
        });
        connect(&timer, &QTimer::timeout, this, [this]() {
            setCursor(std::min(cursor + 8, int(history.size()) - 1));
            if (cursor + 1 >= int(history.size()))
                pause();
        });
        canvas->history = &history;
        graph->distances = &distances;
        canvas->edit = [this](int bob, QPointF screenRelative) {
            pause();
            // Начинаем редактирование с показанного состояния; скорости при новом старте нулевые.
            if (history.size() > 1) {
                initialA = history[size_t(cursor)].a;
                initialB = history[size_t(cursor)].b;
                initialA[1] = initialA[3] = initialB[1] = initialB[3] = 0;
            }
            auto &state = canvas->active == 0 ? initialA : initialB;
            geometry::Point anchor =
                bob == 0 ? geometry::Point{} : geometry::pendulumPositions(state)[0];
            auto world = geometry_qt::toGeometryPoint(screenRelative);
            double x = world.x - anchor.x, y = world.y - anchor.y;
            if (std::hypot(x, y) > 1e-8)
                state[bob == 0 ? 0 : 2] = std::atan2(x, -y);
            history = {{initialA, initialB}};
            distances = {separation(history[0])};
            cursor = 0;
            canvas->cursor = 0;
            graph->cursor = 0;
            canvas->update();
            graph->update();
        };
        canvas->finish = [this]() { rebuild(); };
        initialB = initialA;
        initialB[2] += perturbation->value();
        rebuild();
    }
    double separation(const Frame &f) const {
        auto a = geometry::pendulumPositions(f.a)[1], b = geometry::pendulumPositions(f.b)[1];
        return std::hypot(a.x - b.x, a.y - b.y);
    }
    void pause() {
        timer.stop();
        if (play)
            play->setText("Воспроизвести");
    }
    void rebuild() {
        pause();
        history.clear();
        distances.clear();
        size_t count = size_t(std::round(duration->value() / dt));
        history.reserve(count + 1);
        distances.reserve(count + 1);
        Frame frame{initialA, initialB};
        history.push_back(frame);
        distances.push_back(separation(frame));
        for (size_t i = 0; i < count; ++i) {
            frame.a = geometry::rk4Step(frame.a, dt);
            frame.b = geometry::rk4Step(frame.b, dt);
            history.push_back(frame);
            distances.push_back(separation(frame));
        }
        {
            QSignalBlocker block(timeline);
            timeline->setRange(0, int(history.size()) - 1);
        }
        setCursor(0);
    }
    void setCursor(int index) {
        if (history.empty())
            return;
        cursor = std::clamp(index, 0, int(history.size()) - 1);
        canvas->cursor = cursor;
        graph->cursor = cursor;
        {
            QSignalBlocker block(timeline);
            timeline->setValue(cursor);
        }
        double energy = geometry::pendulumEnergy(history[size_t(cursor)].a),
               initialEnergy = geometry::pendulumEnergy(history[0].a);
        info->setText(
            QString("t = %1 с / %2 с\n|B₂ − A₂| = %3 м\nНачальное расхождение: %4 м\nИзменение "
                    "энергии A: %5 Дж\n\nПолзунок снизу: перемотка в обе стороны. График "
                    "рисуется по мере движения до текущего момента; красная линия — текущее время.")
                .arg(cursor * dt, 0, 'f', 3)
                .arg(duration->value())
                .arg(distances[size_t(cursor)], 0, 'g', 6)
                .arg(distances[0], 0, 'g', 4)
                .arg(energy - initialEnergy, 0, 'g', 4));
        canvas->update();
        graph->update();
    }
    void smokeTest() {
        ensure(history.size() == 30001, "60 second RK4 recording");
        ensure(*std::max_element(distances.begin(), distances.end()) > 0.1,
               "chaotic divergence visible");
        // Проверяем сам рисунок: в будущей части оси не должно быть фиолетовой линии.
        auto purplePixels = [this](int firstX) {
            auto image = graph->grab().toImage();
            int count = 0;
            for (int y = 25; y < image.height() - 40; ++y)
                for (int x = firstX; x < image.width() - 20; ++x) {
                    auto color = image.pixelColor(x, y);
                    if (color.blue() > 180 && color.red() > 80 && color.red() < 180 &&
                        color.green() < 130)
                        ++count;
                }
            return count;
        };
        timeline->setValue(7500);
        ensure(purplePixels(65) > 0, "elapsed graph is drawn");
        ensure(purplePixels(int(65 + 0.4 * (graph->width() - 85))) == 0, "future graph is hidden");
        timeline->setValue(12000);
        ensure(cursor == 12000, "seek forward");
        timeline->setValue(4000);
        ensure(cursor == 4000, "seek backward");
        ensure(purplePixels(int(65 + 0.25 * (graph->width() - 85))) == 0,
               "rewind hides later graph data");
        play->click();
        ensure(timer.isActive(), "playback timer");
        QMetaObject::invokeMethod(&timer, "timeout", Qt::DirectConnection);
        ensure(cursor == 4008, "timer advances timeline");
        pause();
        setCursor(0);
        auto positions = geometry::pendulumPositions(initialA);
        auto start = canvas->screen(positions[1]);
        simulateDrag(canvas, start, start + QPointF(25, -20));
        ensure(cursor == 0 && history.size() == 30001,
               "mouse initial conditions rebuild recording");
        initialA = {2.0943951023931953, 0, -0.17453292519943295, 0};
        initialB = initialA;
        initialB[2] += perturbation->value();
        rebuild();
        setCursor(15000);
    }
};
