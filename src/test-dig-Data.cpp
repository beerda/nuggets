#include <testthat.h>
#include "common.h"
#include "dig/Data.h"

context("dig/Data.h") {
    test_that("accesses columns and flags") {
        List values = List::create(
            LogicalVector::create(true, false),
            NumericVector::create(1.0, 2.0),
            LogicalVector::create(false, true),
            LogicalVector::create(true, true)
        );
        LogicalVector isCondition = LogicalVector::create(true, false, true, false);
        LogicalVector isFocus = LogicalVector::create(false, true, true, false);
        Data data(values, isCondition, isFocus);

        expect_true(data.size() == 4);
        expect_true(data.isCondition(0));
        expect_true(!data.isFocus(0));
        expect_true(!data.isCondition(1));
        expect_true(data.isFocus(1));
        expect_true(data.isCondition(2));
        expect_true(data.isFocus(2));
        expect_true(!data.isCondition(3));
        expect_true(!data.isFocus(3));

        LogicalVector logical = data[0];
        NumericVector numeric = data[1];
        expect_true(logical[0]);
        expect_true(!logical[1]);
        expect_true(numeric[0] == 1.0);
        expect_true(numeric[1] == 2.0);
    }

    test_that("rejects vectors with different lengths") {
        List values = List::create(LogicalVector::create(true));

        bool threw = false;
        try {
            Data data(
                values,
                LogicalVector::create(true, false),
                LogicalVector::create(false)
            );
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        expect_true(threw);

        threw = false;
        try {
            Data data(
                values,
                LogicalVector::create(true),
                LogicalVector::create(false, true)
            );
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        expect_true(threw);
    }

    test_that("allLogical ignores columns that are neither") {
        List values = List::create(
            LogicalVector::create(true, false),
            NumericVector::create(1.0, 2.0),
            LogicalVector::create(false, true),
            NumericVector::create(3.0, 4.0)
        );
        LogicalVector conditionFlags = LogicalVector::create(true, false, true, false);
        LogicalVector focusFlags = LogicalVector::create(false, false, true, false);
        LogicalVector nonLogicalConditionFlags = LogicalVector::create(true, true, true, false);
        LogicalVector nonLogicalFocusFlags = LogicalVector::create(false, true, true, false);

        Data data(
            values,
            conditionFlags,
            focusFlags
        );
        expect_true(data.allLogical());

        Data nonLogical1(
            values,
            nonLogicalConditionFlags,
            nonLogicalFocusFlags
        );
        expect_true(!nonLogical1.allLogical());

        Data nonLogical2(
            values,
            conditionFlags,
            nonLogicalFocusFlags
        );
        expect_true(!nonLogical2.allLogical());

        Data nonLogical3(
            values,
            nonLogicalConditionFlags,
            focusFlags
        );
        expect_true(!nonLogical3.allLogical());
    }

    test_that("counts true values once for condition, focus, both, and neither") {
        LogicalVector v1 = LogicalVector::create(true, false, true, false, false); // 2
        LogicalVector v2 = LogicalVector::create(true, true, false, true, true);   // 4
        LogicalVector v3 = LogicalVector::create(true, true, false, false, true);  // 3
        NumericVector neither = NumericVector::create(1.0, 1.0, 1.0, 1.0, 1.0);

        {
            List values = List::create(v1, v2, v3, neither);
            LogicalVector conditions = LogicalVector::create(true, false, true, false);
            LogicalVector foci = LogicalVector::create(false, false, false, false);
            Data d(values, conditions, foci);
            expect_true(d.countTrueValues() == 5);
        }

        {
            List values = List::create(v1, v2, v3, neither);
            LogicalVector conditions = LogicalVector::create(false, false, false, false);
            LogicalVector foci = LogicalVector::create(false, true, false, false);
            Data d(values, conditions, foci);
            expect_true(d.countTrueValues() == 4);
        }

        {
            List values = List::create(v1, v2, v3, neither);
            LogicalVector conditions = LogicalVector::create(true, true, false, false);
            LogicalVector foci = LogicalVector::create(false, true, true, false);
            Data d(values, conditions, foci);
            expect_true(d.countTrueValues() == 9);
        }
    }
}
