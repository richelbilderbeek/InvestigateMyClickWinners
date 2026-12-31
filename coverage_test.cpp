// Tests of the corner cases, to reach 100% code coverage
#include <sstream>
#include <stdexcept>

#include <boost/test/unit_test.hpp>

#include "bank.h"
#include "calendar.h"
#include "clickcard.h"
#include "company.h"
#include "person.h"
#include "simulation.h"
#include "simulation_parameters.h"
#include "transfer_strategy.h"
#include "winner_package.h"
#include "winner_package_name.h"

using namespace ribi::imcw;

BOOST_AUTO_TEST_CASE(imcw_coverage_company)
{
  using boost::gregorian::date;
  //A customer cannot be added twice
  {
    person p("Mr A");
    company c;
    c.add(p);
    BOOST_CHECK_THROW(c.add(p), std::logic_error);
  }
  #ifndef NDEBUG
  //A person that is not a customer cannot be banned
  {
    person p("Mr B");
    company c;
    BOOST_CHECK_THROW(c.ban(p), std::logic_error);
  }
  #endif
  //A person with a ClickCard cannot buy a WinnerPackage
  {
    bank b;
    person p("Mr C");
    company c;
    p.add_click_card(click_card(date(2015,6,15)));
    //A ClickCard is valid from the next month
    BOOST_CHECK_THROW(
      c.buy_winner_package(p,winner_package_name::starter,p.get_balance(),b,date(2015,8,1)),
      std::logic_error
    );
  }
  //Distributing the profit without winners puts it in the reserves
  {
    bank b;
    calendar cal;
    company c;
    c.distribute_net_profit(b, cal);
    BOOST_CHECK(c.get_balance_reserves().get_value() == money(0.0));
  }
}

BOOST_AUTO_TEST_CASE(imcw_coverage_person)
{
  person p("Mr D");
  BOOST_CHECK_THROW(p.remove_card(), std::logic_error);
  std::stringstream s;
  s << p;
  BOOST_CHECK(s.str().find("ClickCard: none") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(imcw_coverage_strategies_and_packages)
{
  using boost::gregorian::date;
  const person p("Mr E");
  BOOST_CHECK(!before_expiration_of_click_card()(p, date(2015,6,15)));
  for (const std::string s: { "Starter", "Basic", "Junior", "Senior", "Master", "Executive" })
  {
    BOOST_CHECK(winner_package(to_winner_package_name(s)).get_n_winners() > 0);
  }
  BOOST_CHECK_THROW(to_winner_package_name("nonsense"), std::logic_error);
}

BOOST_AUTO_TEST_CASE(imcw_coverage_simulation)
{
  using boost::gregorian::date;
  BOOST_CHECK_THROW(create_parser("("), std::logic_error);
  //Functions that cannot be evaluated give zero profit
  {
    const simulation_parameters parameters(
      person("Mister X"), {}, date(2015,1,15), date(2015,3,15), "1/0", "1/0", 42
    );
    BOOST_CHECK(parameters.get_profit_webshop_per_year(date(2015,2,1), 1) == money(0.0));
    BOOST_CHECK(parameters.get_profit_website_per_month(date(2015,2,1), 1) == money(0.0));
  }
  //A focal person with a two-year membership buys a second ClickCard and transfers money
  {
    //A membership must end in the future
    const date start = boost::gregorian::day_clock::local_day();
    const simulation_parameters parameters(
      person("Mister X", start + boost::gregorian::years(2)),
      { person("Mister Y", start + boost::gregorian::years(1)) },
      start,
      //Long enough to transfer money, for any start date
      start + boost::gregorian::months(36),
      "100.0",
      "100.0",
      42
    );
    simulation s(parameters);
    bool has_transferred{false};
    while (!s.is_done())
    {
      const money before{s.get_focal_person().get_balance().get_value()};
      s.do_timestep();
      if (s.get_focal_person().get_balance().get_value() > before) { has_transferred = true; }
    }
    BOOST_CHECK(has_transferred);
    BOOST_CHECK(!s.get_version().empty());
    BOOST_CHECK(!s.get_version_history().empty());
  }
}
