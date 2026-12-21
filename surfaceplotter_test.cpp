// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include <QApplication>
#include <QDoubleSpinBox>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>

#include <qwt/qwt_plot.h>
#include <qwt/qwt_text.h>

#include "fparser.hh"
#include "qtsurfaceplottermenudialog.h"
#include "qtsurfaceplotterqwtdialog.h"
#include "qtsurfaceplotterribidialog.h"
#include "qtsurfaceplotwidget.h"
#include "qwtsurfaceplotterdata.h"
#include "qwtsurfaceplotterplot.h"
#include "qwtsurfaceplotterzoomer.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer;
  QObject::connect(timer, &QTimer::timeout,
    []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_rescale()
{
  check(ribi::Rescale(2.0, 1.0, 5.0, 0.0, 100.0) > 24.9999, "Rescale, lower bound");
  check(ribi::Rescale(2.0, 1.0, 5.0, 0.0, 100.0) < 25.0001, "Rescale, upper bound");
}

void test_data()
{
  const auto f = std::make_shared<FunctionParser>();
  f->Parse("1/x", "x,y");
  const ribi::QwtSurfacePlotterData data(f, -1.0, 1.0, -1.0, 1.0, -1.0, 1.0);
  check(data.value(0.5, 0.0) == 2.0, "Data gives the function value");
  check(data.value(0.0, 0.0) == 0.0, "Data gives zero where the function cannot be evaluated");
}

void test_plot()
{
  ribi::QwtSurfacePlotterPlot plot;
  plot.SetData("x+y", -2.0, 2.0, -2.0, 2.0, -4.0, 4.0);
  plot.showContour(false);
  plot.showSpectrogram(false);
  try
  {
    plot.SetData("(", -1.0, 1.0, -1.0, 1.0, -1.0, 1.0);
    check(false, "Unparsable function must throw");
  }
  catch (const std::logic_error&)
  {
    // OK
  }
}

void test_zoomer()
{
  QwtPlot plot;
  ribi::QwtSurfacePlotterZoomer zoomer(plot.canvas());
  const QwtText text{zoomer.trackerTextF(QPointF(0.5, 0.5))};
  check(!text.isEmpty(), "Zoomer gives a tracker text");
}

void test_widget()
{
  ribi::QtSurfacePlotWidget w;
  w.resize(50, 40);
  w.show();
  struct Constant : public ribi::QtSurfacePlotWidget::Function
  {
    double operator()(const double, const double) const noexcept override { return 1.0; }
  };
  w.Plot(Constant(), -1.0, 1.0, -1.0, 1.0);
  w.resize(60, 50);
  QApplication::processEvents();
}

void test_qwt_dialog()
{
  ribi::QtSurfacePlotterQwtDialog d;
  d.show();
  check(d.windowTitle() == "Function plotted successfully", "Qwt dialog plots the default function");
  QLineEdit * const equation = d.findChild<QLineEdit*>("edit_equation");
  equation->setText("(");
  check(d.windowTitle() == "Function cannot not be parsed", "Qwt dialog detects an unparsable function");
  equation->setText("x*y");
  check(d.windowTitle() == "Function plotted successfully", "Qwt dialog plots a function");
  const std::vector<std::pair<std::string,std::string>> ranges {
    { "edit_minx", "edit_maxx" },
    { "edit_miny", "edit_maxy" },
    { "edit_minz", "edit_maxz" }
  };
  for (const auto& range: ranges)
  {
    QDoubleSpinBox * const min_box = d.findChild<QDoubleSpinBox*>(range.first.c_str());
    QDoubleSpinBox * const max_box = d.findChild<QDoubleSpinBox*>(range.second.c_str());
    max_box->setValue(min_box->value());
    check(d.windowTitle().contains("must be smaller"), "Qwt dialog detects an invalid " + range.first);
    max_box->setValue(1.0);
    check(d.windowTitle() == "Function plotted successfully", "Qwt dialog accepts a valid " + range.first);
  }
  press_key(d, Qt::Key_Up);
  press_key(d, Qt::Key_Down);
  press_key(d, Qt::Key_Right);
  press_key(d, Qt::Key_Left);
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Qwt dialog stays open on other keys");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the Qwt dialog");
}

void test_ribi_dialog()
{
  ribi::QtSurfacePlotterRibiDialog d;
  d.show();
  d.resize(300, 200);
  QApplication::processEvents();
  check(d.windowTitle() == "Function plotted successfully", "Ribi dialog plots the default function");
  for (const std::string name: { "edit_minx", "edit_miny", "edit_maxx", "edit_maxy" })
  {
    QLineEdit * const edit = d.findChild<QLineEdit*>(name.c_str());
    const QString text = edit->text();
    edit->setText("not a number");
    check(d.windowTitle().contains("not a valid double"), "Ribi dialog detects an invalid " + name);
    edit->setText(text);
  }
  QLineEdit * const equation = d.findChild<QLineEdit*>("edit_equation");
  equation->setText("(");
  check(d.windowTitle() == "Function cannot not be parsed", "Ribi dialog detects an unparsable function");
  equation->setText("1/x");
  check(d.windowTitle() == "Function plotted successfully", "Ribi dialog plots a function with a singularity");
  d.findChild<QLineEdit*>("edit_maxx")->setText("-1.0");
  check(d.windowTitle().contains("must be smaller"), "Ribi dialog detects an invalid x range");
  d.findChild<QLineEdit*>("edit_maxx")->setText("1.0");
  d.findChild<QLineEdit*>("edit_maxy")->setText("-1.0");
  check(d.windowTitle().contains("must be smaller"), "Ribi dialog detects an invalid y range");
  d.findChild<QLineEdit*>("edit_maxy")->setText("1.0");
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Ribi dialog stays open on other keys");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the Ribi dialog");
}

void test_menu_dialog()
{
  ribi::QtSurfacePlotterMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_qwt")->click();
  d.findChild<QPushButton*>("button_ribi")->click();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_rescale();
  test_data();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_plot();
  test_zoomer();
  test_widget();
  test_qwt_dialog();
  test_ribi_dialog();
  test_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
