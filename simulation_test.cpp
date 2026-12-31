#include "simulation.h"

#include <boost/test/unit_test.hpp>

using namespace ribi::imcw;

BOOST_AUTO_TEST_CASE(imcw_simulation)
{
  #ifdef FIX_ISSUE_22
  //const boost::gregorian::date today = boost::gregorian::day_clock::local_day();
  //If a member wants to be member for a year,
  //then after a year, the ClickCard is not valid any more
  //and the balance will be -100 euro
  {
    const boost::gregorian::date d(2015,1,15);
    const auto membership_end = d + boost::gregorian::years(1);
    const auto simulation_end = d + boost::gregorian::months(15);
    const simulation_parameters parameters(
      person("Mister X",membership_end),
      {},
      d,
      simulation_end,
      "0.0",
      "0.0",
      42
    );
    simulation s(parameters);
    while (!s.is_done()) { s.do_timestep(); }
    const auto p = s.get_focal_person();
    BOOST_CHECK(!p.has_valid_click_card(
      s.get_calendar().get_today()
      )
    );
    BOOST_CHECK(p.get_balance().get_value() == money(-100.0));
  }
  #endif // FIX_ISSUE_22
  //When you buy a ClickCard, first income will be at
  //the end of the next month
  {
    const boost::gregorian::date purchase_date(2015,1,15);
    const auto simulation_end = purchase_date + boost::gregorian::months(15);
    const simulation_parameters parameters(
      person("Mister X"),
      {},
      purchase_date,
      simulation_end,
      "100.0",
      "100.0",
      42
    );
    simulation s(parameters);
    BOOST_CHECK(!s.get_focal_person().has_valid_click_card(purchase_date));
    //No income at the end of January
    while (s.get_calendar().get_today() != boost::gregorian::date(2015,2,28))
    {
      s.do_timestep();
    }
    {
      const auto p = s.get_focal_person();
      BOOST_CHECK(p.has_valid_click_card(s.get_calendar().get_today()));
      BOOST_REQUIRE(p.get_n_winners() == 1);
      BOOST_CHECK(p.get_winners()[0].get_value() == money(0.0));
      BOOST_CHECK(p.get_bank_wallet().get_value() == money(0.0));
      BOOST_CHECK(p.get_shop_wallet().get_value() == money(0.0));
    }
    //First income at the end of February
    s.do_timestep();
    {
      const auto p = s.get_focal_person();
      const bool has_income
        = p.get_shop_wallet().get_value() > money(0.0)
        || (p.get_n_winners() > 0 && p.get_winners()[0].get_value() > money(0.0))
      ;
      BOOST_CHECK(has_income);
    }
  }
}
