/**********************************************************************
 * nuggets: An R framework for exploration of patterns in data
 * Copyright (C) 2025 Michal Burda
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 **********************************************************************/


#include <utility>

#include "common.h"
#include "timer.h"
#include "dig/BitChain.h"
#include "dig/Data.h"
#include "dig/SparseBitChain.h"
#include "dig/FloatChain.h"
#include "dig/CallbackCaller.h"
#include "dig/AssocStorage.h"
#include "dig/ItemsetStorage.h"
#include "dig/Config.h"
#include "dig/ChainCollection.h"
#include "dig/Digger.h"


#define BIT_CHAIN_DENSE BitChain
#define BIT_CHAIN_SPARSE SparseBitChain

#ifdef __arm64__
    // MacOS
    #define GOGUEN_CHAIN FloatChain<TNorm::GOGUEN>
    #define GOEDEL_CHAIN FloatChain<TNorm::GOEDEL>
    #define LUKASIEWICZ_CHAIN FloatChain<TNorm::LUKASIEWICZ>
#else
    // Linux or Windows
    #include "dig/FubitChain.h"
    #define GOGUEN_CHAIN FloatChain<TNorm::GOGUEN>
    #define GOEDEL_CHAIN FubitChain<TNorm::GOEDEL, 8>
    #define LUKASIEWICZ_CHAIN FubitChain<TNorm::LUKASIEWICZ, 8>
#endif

//include "dig/SimdChain.h"
//define GOEDEL_CHAIN SimdChain<TNorm::GOEDEL>
//define GOGUEN_CHAIN SimdChain<TNorm::GOGUEN>
//define LUKASIEWICZ_CHAIN SimdChain<TNorm::LUKASIEWICZ>

//define GOGUEN_CHAIN FubitChain<TNorm::GOGUEN, 8>


template<
    template<typename, typename> class ALGORITHM,
    typename STORAGE
>
class Dispatcher {
public:
    Dispatcher(const Data& data,
               const Config& config)
        : data(data),
          config(config)
    { }

    template<typename... STORAGE_ARGS>
    List dispatch(STORAGE_ARGS&&... storageArgs) {
        if (data.allLogical()) {
            size_t count = data.countTrueValues();
            if (count * BITCHAIN_SPARSENESS_LIMIT < data.size() * config.getNrow()) {
                return this->template runAlgorithm<BIT_CHAIN_SPARSE, STORAGE_ARGS...>(
                        std::forward<STORAGE_ARGS>(storageArgs)...);
            }
            else {
                return this->template runAlgorithm<BIT_CHAIN_DENSE, STORAGE_ARGS...>(
                        std::forward<STORAGE_ARGS>(storageArgs)...);
            }
        }
        else if (config.getTNorm() == TNorm::GOEDEL) {
            return this->template runAlgorithm<GOEDEL_CHAIN, STORAGE_ARGS...>(
                    std::forward<STORAGE_ARGS>(storageArgs)...);
        }
        else if (config.getTNorm() == TNorm::GOGUEN) {
            return this->template runAlgorithm<GOGUEN_CHAIN, STORAGE_ARGS...>(
                    std::forward<STORAGE_ARGS>(storageArgs)...);
        }
        else if (config.getTNorm() == TNorm::LUKASIEWICZ) {
            return runAlgorithm<LUKASIEWICZ_CHAIN, STORAGE_ARGS...>(
                    std::forward<STORAGE_ARGS>(storageArgs)...);
        }

        stop("internal error in dispatchDig()");
    }

private:
    const Data& data;
    const Config& config;

    template<typename CHAIN, typename... STORAGE_ARGS>
    List runAlgorithm(STORAGE_ARGS&&... storageArgs) {
        START_TIMER(t, "runAlgorithm - initialization");

        if (config.hasWeights()) {
            CHAIN::setWeights(config.getWeights());
        }
        else {
            CHAIN::resetWeights();
        }

        STORAGE storage(config, std::forward<STORAGE_ARGS>(storageArgs)...);
        ALGORITHM<CHAIN, STORAGE> alg(config, data, storage);

        STOP_TIMER(t);

        BLOCK_TIMER(bt, "runAlgorithm - run");
        alg.run();

        return alg.getResult();
    }
};


// [[Rcpp::export]]
List dig_(const List& dataList,
          const CharacterVector& namesVector,
          const LogicalVector& isCondition,
          const LogicalVector& isFocus,
          const Function& callback,
          const List& confList)
{
    START_TIMER(bt, "dig_");

    Config config(confList, namesVector);
    Data data(dataList, isCondition, isFocus);
    Dispatcher<Digger, CallbackCaller> dispatcher(data, config);
    List result = dispatcher.dispatch(callback);

    STOP_TIMER(bt);
    CLEAR_INC_TIMERS();

    return result;
}


// [[Rcpp::export]]
List dig_associations_(const List& dataList,
                       const CharacterVector& namesVector,
                       const LogicalVector& isCondition,
                       const LogicalVector& isFocus,
                       const Function& callback,
                       const List& confList)
{
    START_TIMER(bt, "dig_associations_");

    Config config(confList, namesVector);
    Data data(dataList, isCondition, isFocus);
    Dispatcher<Digger, AssocStorage> dispatcher(data, config);
    List result = dispatcher.dispatch();

    STOP_TIMER(bt);
    CLEAR_INC_TIMERS();

    return result;
}


// [[Rcpp::export]]
List dig_itemsets_(const List& dataList,
                   const CharacterVector& namesVector,
                   const LogicalVector& isCondition,
                   const LogicalVector& isFocus,
                   const Function& callback,
                   const List& confList)
{
    START_TIMER(bt, "dig_itemsets_");

    Config config(confList, namesVector);
    Data data(dataList, isCondition, isFocus);
    Dispatcher<Digger, ItemsetStorage> dispatcher(data, config);
    List result = dispatcher.dispatch();

    STOP_TIMER(bt);
    CLEAR_INC_TIMERS();

    return result;
}
