// Tests the Qt dialog, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <string>

#include <QApplication>
#include <QCalendarWidget>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>

#include "qtinvestigatemyclickwinnersmaindialog.h"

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

} //~namespace

int main(int argc, char * argv[])
{
  QApplication app(argc, argv);
  ribi::imcw::QtMainDialog d;
  d.show();
  QLabel * const label_error = d.findChild<QLabel*>("label_error");

  //Invalid and valid formulas
  d.findChild<QLineEdit*>("edit_profit_webshop_euro_per_year")->setText("(");
  check(label_error->text() != "Error: none", "An invalid webshop formula is detected");
  d.findChild<QLineEdit*>("edit_profit_webshop_euro_per_year")->setText("100.0");
  d.findChild<QLineEdit*>("edit_profit_website_euro_per_month")->setText("(");
  check(label_error->text() != "Error: none", "An invalid website formula is detected");
  d.findChild<QLineEdit*>("edit_profit_website_euro_per_month")->setText("100.0");
  check(label_error->text() == "Error: none", "Valid formulas");

  //Without and with other customers
  d.findChild<QSpinBox*>("box_n_other_customers")->setValue(0);
  d.findChild<QSpinBox*>("box_n_other_customers")->setValue(2);

  //Selecting dates
  QCalendarWidget * const calendar_start = d.findChild<QCalendarWidget*>("calendar_start");
  QCalendarWidget * const calendar_end = d.findChild<QCalendarWidget*>("calendar_end");
  emit calendar_start->clicked(calendar_start->selectedDate());
  emit calendar_end->clicked(calendar_end->selectedDate());

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
