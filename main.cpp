#include <AppStyle.h>
#include <cxxabi.h>
#include <MainWindow.h>
#include <PreSim.h>
#include <QApplication>
#include <QSurfaceFormat>
#include <stacktrace>

static void onTerminate() {
    // стек снимаем первым, пока мы ещё в точке выброса
    auto trace = std::stacktrace::current();

    std::cerr << "\n=== unhandled exception ===\n";
    if (auto eptr = std::current_exception()) {
        const std::type_info* t = abi::__cxa_current_exception_type();
        int status = 0;
        char* name = t ? abi::__cxa_demangle(t->name(), nullptr, nullptr, &status) : nullptr;
        std::cerr << "type:  " << (name ? name : (t ? t->name() : "unknown")) << "\n";
        std::free(name);

        try { std::rethrow_exception(eptr); }
        catch (const std::exception& e) { std::cerr << "what: " << e.what() << "\n"; }
        catch (...)                     { std::cerr << "what: (не наследник std::exception)\n"; }
    }
    std::cerr << "stacktrace:\n" << std::hex;
    // только адреса: символы внутри процесса не разбираем
    for (const auto& f : trace)
        std::cerr << "0x" << f.native_handle() << '\n';
    std::cerr << std::flush;
    std::abort();
}

int main(int argc, char* argv[]) {
    // показывает стек трейс при исключении
    std::set_terminate(onTerminate);

    // сглаживание
    QSurfaceFormat fmt;
    fmt.setSamples(4);
    QSurfaceFormat::setDefaultFormat(fmt);

    QApplication a{argc, argv};

    // свой стиль
    a.setStyle(new AppStyle);

    auto *preSim = new PreSimWidget;
    preSim->setAttribute(Qt::WA_DeleteOnClose);
    preSim->show();

    QObject::connect(preSim, &PreSimWidget::finished, [=](Experiment *experiment, double dt, uint64_t seed) {
        preSim->close();

        auto *w = new MainWindow(experiment, dt, seed);
        w->setAttribute(Qt::WA_DeleteOnClose);
        w->show();
    });

    return a.exec();
}
