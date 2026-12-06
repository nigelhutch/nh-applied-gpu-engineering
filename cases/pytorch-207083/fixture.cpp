// Source-derived isolated HOST fixture. Copyright upstream notice: Microsoft / AMD, PyTorch; see exact pinned source. No actual Torch linkage or GPU.
// Upstream function bodies retained; adapters: exception/log shims, c10::fmap and standalone manager/context/validator declarations.
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#define TORCH_CUDA_CPP_API
#define TUNABLE_LOG1(...) ((void)0)
#define TUNABLE_LOG2(...) ((void)0)
#define TORCH_WARN(...) ((void)0)
struct CheckFailure : std::runtime_error { CheckFailure():std::runtime_error("fixture TORCH_CHECK"){} };
#define TORCH_CHECK(x) do { if (!(x)) throw CheckFailure(); } while(false)
namespace c10 { template<class M,class F> auto fmap(const M& m,F f) { std::vector<std::string> v; for(const auto& item:m) v.push_back(f(item)); return v; } }
static const char* fixture_version;
#define TORCH_VERSION fixture_version
enum TORCH_CUDA_CPP_API TuningStatus {
  OK = 0,
  FAIL = 1,
  UNSUPPORTED = 2,
};
class TORCH_CUDA_CPP_API ResultEntry {
  public:
    explicit ResultEntry(std::string  key, double time) : key_(std::move(key)), time_(time) {}
    explicit ResultEntry(std::string  key, double time, std::string blas_sig ) : key_(std::move(key)), time_(time), blas_sig_(std::move(blas_sig)) {}
    bool operator==(const ResultEntry& other) const { return key_ == other.key_; }
    bool operator!=(const ResultEntry& other) const { return key_ != other.key_; }
    operator std::string () { return key_; }
    std::string GetKey() const { return key_; }
    double GetTime() const { return time_; }
    friend std::ostream& operator<<(std::ostream& stream, const ResultEntry& entry);
    static ResultEntry Null() { return ResultEntry("Null", 0.0); }
    static ResultEntry Default() { return ResultEntry("Default", 0.0); }

  private:
    std::string key_;
    double time_;
    std::string blas_sig_;
};
typedef std::unordered_map<std::string, ResultEntry> KernelMap;
typedef std::unordered_map<std::string, KernelMap> ResultsMap;
typedef std::unordered_map<std::string, std::unordered_set<std::string>> UntunedMap;

struct TORCH_CUDA_CPP_API TuningResults {
  // Validates if these results are compatible with the libraries
  std::unordered_map<std::string, std::string> validators;

  // Mapping from Callable signature to Callable's tuning result
  ResultsMap results;
};


class TuningResultsManager {
  std::mutex lock_;
  ResultsMap results_;
 public:
  void AddImpl(const std::string&,const std::string&,ResultEntry,KernelMap&);
  void DisjointMergeImpl(const std::string&,const KernelMap&,ResultsMap&);
  void Load(const ResultsMap&);
  ResultsMap Dump();
};
class TuningResultsValidator {
 public:
  using GetFunc = std::function<std::string()>;
  using ValidateFunc = std::function<TuningStatus(const std::string&)>;
  using GetValidateFuncs = std::unordered_map<std::string,std::pair<GetFunc,ValidateFunc>>;
  static constexpr const std::array mandatory_keys{"PT_VERSION"};
 private:
  GetValidateFuncs validators_;
 public:
  TuningResultsValidator(){
    RegisterValidator("PT_VERSION", [](){return GetPyTorchVersion();}, [this](auto&& k){return ValidatePyTorchVersion(std::forward<decltype(k)>(k));});
    // Local positive/negative callback control; no claim of real HIP/CUDA validator construction.
    RegisterValidator("LAB_VERSION", [](){return "fixture-v1";}, [](const std::string& v){ if(v=="fixture-v1")return OK;if(v=="fixture-unsupported")return UNSUPPORTED;return FAIL;});
  }
  std::unordered_map<std::string,std::string> GetAllValidators() const;
  TuningStatus ValidateAll(const std::unordered_map<std::string,std::string>&) const;
  void RegisterValidator(const std::string&,const GetFunc&,const ValidateFunc&);
  static std::string GetPyTorchVersion();
  TuningStatus ValidatePyTorchVersion(const std::string&) const;
};
class TuningContext {
 public:
  TuningResultsValidator validator;
  TuningResultsManager manager;
  int manager_gets=0;
  TuningResultsValidator& GetTuningResultsValidator(){return validator;}
  TuningResultsManager& GetTuningResultsManager(){++manager_gets;return manager;}
  TuningStatus LoadTuningResults(const TuningResults& tr);
  TuningStatus ProposedGuard(const TuningResults& tr);
  bool FileGateOnly(const TuningResults& tr);
};
void TuningResultsManager::AddImpl(const std::string& op_signature,
    const std::string& params_signature,
    ResultEntry best,
    KernelMap& kernel_map) {
  auto [it, inserted] =
      kernel_map.try_emplace(params_signature, std::move(best));
  if (!inserted) {
    if (it->second != best) {
      TUNABLE_LOG1(op_signature, "(", params_signature, ") already has a best kernel ",
          "id=", it->second, " selected, want to add a different best kernel ", best,
          ", the new kernel id will be ignored.");
    }
    return;
  }

  TUNABLE_LOG2(op_signature, "(", params_signature, ") -> ", it->second);
}

void TuningResultsManager::DisjointMergeImpl(
    const std::string& op_signature,
    const KernelMap& kernel_map,
    /*out*/ std::unordered_map<std::string, KernelMap>& results) {
  auto it = results.find(op_signature);
  if (it == results.end()) {
    for (const auto& [param_sig, kernel_id] : kernel_map) {
      TUNABLE_LOG2(op_signature, "(", param_sig, ") -> ", kernel_id);
    }
    results[op_signature] = kernel_map;
    return;
  }

  for (const auto& [params_signature, best] : kernel_map) {
    AddImpl(op_signature, params_signature, best, it->second);
  }
}

void TuningResultsManager::Load(const std::unordered_map<std::string, KernelMap>& results_to_load) {
  TUNABLE_LOG1("Loading results");
  std::scoped_lock l{lock_};
  for (const auto& [op_signature, kernel_map] : results_to_load) {
    DisjointMergeImpl(op_signature, kernel_map, results_);
  }
}

ResultsMap TuningResultsManager::Dump() {
  std::scoped_lock l{lock_};
  return results_;
}

std::unordered_map<std::string, std::string> TuningResultsValidator::GetAllValidators() const {
  std::unordered_map<std::string, std::string> ret;
  for (const auto& [key, get_validate_func_pair] : validators_) {
    const GetFunc& getter = get_validate_func_pair.first;
    ret[key] = getter();
  }
  return ret;
}

static bool CheckMandatoryKeys(
    const TuningResultsValidator::GetValidateFuncs& gv_funcs,
    const std::unordered_map<std::string, std::string>& to_check) {
  bool passed = true;
  for (const auto& k : TuningResultsValidator::mandatory_keys) {
    if (!gv_funcs.contains(k)) {
      passed = false;
      TUNABLE_LOG1("key=\"", k, "\" is not registered for Get and Validate. ");
    }

    if (!to_check.contains(k)) {
      passed = false;
      TUNABLE_LOG1("key=\"", k, "\" is not provided for validation. ");
    }
  }
  return passed;
}

static bool CheckKeysMatching(
    const TuningResultsValidator::GetValidateFuncs& gv_funcs,
    const std::unordered_map<std::string, std::string>& to_check) {
  auto get_keys = [](const auto& it) -> std::string { return it.first; };
  std::vector<std::string> required_keys = c10::fmap(gv_funcs, get_keys);
  std::vector<std::string> provided_keys = c10::fmap(to_check, get_keys);
  std::sort(required_keys.begin(), required_keys.end());
  std::sort(provided_keys.begin(), provided_keys.end());

  std::unordered_set<std::string> intersection;
  intersection.reserve(std::min(required_keys.size(), provided_keys.size()));
  std::set_intersection(required_keys.cbegin(), required_keys.cend(),
                        provided_keys.cbegin(), provided_keys.cend(),
                        std::inserter(intersection, intersection.end()));
  bool matched = true;
  if (intersection.size() != required_keys.size()) {
    matched = false;
    for (const auto& k : required_keys) {
      if (!intersection.contains(k)) {
        TORCH_WARN("Unmatched validator: \"", k, "\" is required, but the tuning results does not provide it. ");
      }
    }
  }
  if (intersection.size() != provided_keys.size()) {
    matched = false;
    for (const auto& k : provided_keys) {
      if (!intersection.contains(k)) {
        TORCH_WARN("Unmatched validator: \"", k, "\" is provided, but pytorch is unable to consume it. ");
      }
    }
  }
  return matched;
}

TuningStatus TuningResultsValidator::ValidateAll(
        const std::unordered_map<std::string, std::string>& to_validate) const {
  if (!CheckMandatoryKeys(validators_, to_validate)) {
    return FAIL;
  }
  if (!CheckKeysMatching(validators_, to_validate)) {
    return FAIL;
  }

  for (const auto& [key, value] : to_validate) {
    const auto& it = validators_.find(key);
    if (it == validators_.cend()) {
      TORCH_WARN("Failed to lookup validator using key ", key);
      for (const auto& [key2, val2] : validators_) {
        TORCH_WARN("available key ", key2);
      }
      return FAIL;
    }
    const ValidateFunc& validator = it->second.second;
    if (validator(value) != OK) {
      TORCH_WARN("Failed validator: ", key);
      return FAIL;
    }
  }

  return OK;
}

void TuningResultsValidator::RegisterValidator(const std::string& key, const GetFunc& gf, const ValidateFunc& vf) {
  if (validators_.contains(key)) {
    TORCH_WARN("Attempting to re-register validator with key ", key);
  }
  else {
    validators_[key] = std::make_pair(gf, vf);
  }
}

std::string TuningResultsValidator::GetPyTorchVersion() {
  return TORCH_VERSION;
}

TuningStatus TuningResultsValidator::ValidatePyTorchVersion(const std::string& value) const {
  TUNABLE_LOG1("PT_VERSION validation: expect ", value, " to match ", GetPyTorchVersion());
  if (value == GetPyTorchVersion()) {
    return OK;
  }
  return FAIL;
}
TuningStatus TuningContext::LoadTuningResults(const TuningResults& tr) {
  TORCH_CHECK(GetTuningResultsValidator().ValidateAll(tr.validators));
  GetTuningResultsManager().Load(tr.results);
  return OK;
}
TuningStatus TuningContext::ProposedGuard(const TuningResults& tr) {
  TORCH_CHECK(GetTuningResultsValidator().ValidateAll(tr.validators) != FAIL);
  GetTuningResultsManager().Load(tr.results);
  return OK;
}
// ReadFile guard comparison only, after parsing; no file operation or startup behavior model.
bool TuningContext::FileGateOnly(const TuningResults& tr) {
  if (GetTuningResultsValidator().ValidateAll(tr.validators) != FAIL) {
    manager.Load(tr.results);
  } else { return false; }
  return true;
}
struct Case { const char* name; bool accepted; };
static bool deep_equal(const ResultsMap& a,const ResultsMap& b){
 if(a.size()!=b.size())return false;
 for(auto& [op,km]:a){auto i=b.find(op);if(i==b.end()||i->second.size()!=km.size())return false;
  for(auto& [p,e]:km){auto j=i->second.find(p);if(j==i->second.end()||j->second.GetKey()!=e.GetKey()||j->second.GetTime()!=e.GetTime())return false;}}
 return true;
}
static std::string canonical(const ResultsMap& m){
 std::vector<std::string> rows;
 for(auto& [op,km]:m)for(auto& [p,e]:km)rows.push_back(op+":"+p+":"+e.GetKey()+":"+std::to_string(e.GetTime()));
 std::sort(rows.begin(),rows.end()); std::string s;for(auto& row:rows)s+=row+";";return s;
}
static ResultsMap seed(){return {{"opA",{{"existing",ResultEntry("seed",1.25)}}}};}
static ResultsMap payload(){return {{"opA",{{"existing",ResultEntry("replace_attempt",9.0)},{"disjoint",ResultEntry("newA",2.5)}}},{"opB",{{"different_op",ResultEntry("newB",3.75)}}}};}
static ResultsMap union_expected(){return {{"opA",{{"existing",ResultEntry("seed",1.25)},{"disjoint",ResultEntry("newA",2.5)}}},{"opB",{{"different_op",ResultEntry("newB",3.75)}}}};}
int main(){
 std::ofstream out("result.txt"); if(!out)return 3;
 const Case cases[]={{"matched",true},{"stale",false},{"missing_pt",false},{"missing_other",false},{"extra",false},{"failed_callback",false},{"unsupported_callback",false}};
 int rows=0, observation_errors=0,baseline_contract=0,proposed_contract=0,parity_contract=0;
 out<<"version,case,payload,gate,validation,accepted,exception,returned_ok,manager_gets,contract,observation,actual_state,expected_state\n";
 for(const char* version:{"2.16.0","2.17.0"}){
 fixture_version=version;
 for(const auto& c:cases)for(bool nonempty:{false,true})for(int mode=0;mode<3;mode++){
  TuningContext ctx;ctx.manager.Load(seed());
  TuningResults tr;tr.validators=ctx.validator.GetAllValidators();tr.results=nonempty?payload():ResultsMap{};
  std::string name=c.name;
  if(name=="stale")tr.validators["PT_VERSION"]="0.0.0";
  else if(name=="missing_pt")tr.validators.erase("PT_VERSION");
  else if(name=="missing_other")tr.validators.erase("LAB_VERSION");
  else if(name=="extra")tr.validators["LAB_EXTRA"]="ordinary";
  else if(name=="failed_callback")tr.validators["LAB_VERSION"]="fixture-v0";
  else if(name=="unsupported_callback")tr.validators["LAB_VERSION"]="fixture-unsupported";
  const auto actualValidation=ctx.validator.ValidateAll(tr.validators);
  bool accepted=false, threw=false, returnedOK=false, unexpectedException=false;
  try{if(mode==2){accepted=ctx.FileGateOnly(tr);returnedOK=accepted;}else{auto ret=mode==0?ctx.LoadTuningResults(tr):ctx.ProposedGuard(tr);returnedOK=ret==OK;accepted=returnedOK;}}
  catch(const CheckFailure&){threw=true;}catch(...){unexpectedException=true;}
  auto after=ctx.manager.Dump();
  const auto expected=c.accepted&&nonempty?union_expected():seed();
  const auto expectedOriginal=!c.accepted&&nonempty?union_expected():seed();
  const bool expectedAccepted=mode==0?!c.accepted:c.accepted;
  const bool oracleValidation=actualValidation==(c.accepted?OK:FAIL);
  const bool contract=oracleValidation&&!unexpectedException&&accepted==c.accepted&&returnedOK==c.accepted&&threw==(mode!=2&&!c.accepted)&&deep_equal(after,expected)&&ctx.manager_gets==(mode==2?0:(c.accepted?1:0));
  const bool observation=oracleValidation&&!unexpectedException&&accepted==expectedAccepted&&returnedOK==expectedAccepted&&threw==(mode!=2&&!expectedAccepted)&&deep_equal(after,mode==0?expectedOriginal:expected)&&ctx.manager_gets==(mode==2?0:(expectedAccepted?1:0));
  if(!observation)++observation_errors;
  if(contract){if(mode==0)++baseline_contract;else if(mode==1)++proposed_contract;else ++parity_contract;}
  ++rows;
  out<<version<<","<<c.name<<","<<nonempty<<","<<(mode==0?"original":mode==1?"proposed":"file_gate")<<","<<actualValidation<<","<<accepted<<","<<threw<<","<<returnedOK<<","<<ctx.manager_gets<<","<<contract<<","<<observation<<","<<canonical(after)<<","<<canonical(expected)<<"\n";
 }}
 out<<"TOTAL "<<rows<<" OBSERVATION_ERRORS "<<observation_errors<<" ORIGINAL_CONTRACT "<<baseline_contract<<" PROPOSED_CONTRACT "<<proposed_contract<<" FILE_GATE_CONTRACT "<<parity_contract<<"\n";
 return observation_errors==0&&rows==84&&baseline_contract==0&&proposed_contract==28&&parity_contract==28?0:17;
}
