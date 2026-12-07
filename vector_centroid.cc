#define MYSQL_SERVER
#include <my_global.h>
#include <sql_class.h>
#include <item_sum.h>
#include <sql_type_vector.h>
#include <mysql/plugin_function.h>

namespace {

class VectorCentroid final : public Item_sum_plugin {
 public:
  static constexpr size_t dimensions = 3;
  static constexpr size_t result_bytes = dimensions * sizeof(float);

  VectorCentroid(THD *thd, Item *arg) : Item_sum_plugin(thd, arg) {}

  const Type_handler *type_handler() const override {
    return &type_handler_vector;
  }

  bool fix_length_and_dec(THD *) override {
    if (args[0]->type_handler() != &type_handler_vector ||
        args[0]->max_length != result_bytes) {
      my_error(ER_WRONG_ARGUMENTS, MYF(0), "VECTOR_CENTROID");
      return true;
    }
    collation.set(&my_charset_bin);
    max_length = result_bytes;
    decimals = 0;
    set_maybe_null();
    return false;
  }

  void clear() override {
    for (double &total : totals_) total = 0.0;
    count_ = 0;
    null_value = true;
  }

  bool supports_distinct() const override { return false; }

  String *val_str(String *result) override {
    if (aggr) aggr->endup();
    null_value = count_ == 0;
    if (null_value) return nullptr;

    char packed[result_bytes];
    for (size_t i = 0; i < dimensions; ++i) {
      const float mean = static_cast<float>(totals_[i] / count_);
      float4store(packed + i * sizeof(float), mean);
    }
    if (result->copy(packed, result_bytes, &my_charset_bin)) {
      null_value = true;
      return nullptr;
    }
    return result;
  }

  double val_real() override {
    my_error(ER_WRONG_ARGUMENTS, MYF(0), "numeric use of VECTOR_CENTROID");
    null_value = true;
    return 0;
  }
  longlong val_int() override { return static_cast<longlong>(val_real()); }
  my_decimal *val_decimal(my_decimal *) override {
    val_real();
    return nullptr;
  }

  bool get_date(THD *, MYSQL_TIME *, date_mode_t) override {
    my_error(ER_WRONG_ARGUMENTS, MYF(0), "temporal use of VECTOR_CENTROID");
    null_value = true;
    return true;
  }

  LEX_CSTRING func_name_cstring() const override {
    return {STRING_WITH_LEN("vector_centroid")};
  }

  Item *shallow_copy(THD *thd) const override {
    return get_item_copy<VectorCentroid>(thd, this);
  }

 protected:
  bool add_row() override {
    StringBuffer<result_bytes> buffer;
    const String *value = aggregation_arg(0)->val_str(&buffer);
    if (!value) return false;
    if (value->length() != result_bytes) {
      my_error(ER_WRONG_ARGUMENTS, MYF(0), "VECTOR_CENTROID");
      return true;
    }

    for (size_t i = 0; i < dimensions; ++i)
      totals_[i] += get_float(value->ptr() + i * sizeof(float));
    ++count_;
    null_value = false;
    return false;
  }

 private:
  double totals_[dimensions] = {};
  ulonglong count_ = 0;
};

class CreateCentroid final : public Create_func_arg1 {
 public:
  bool is_aggregate() const override { return true; }
  Item *create_1_arg(THD *thd, Item *arg) override {
    return new (thd->mem_root) VectorCentroid(thd, arg);
  }
};

CreateCentroid builder;
Plugin_function descriptor(&builder);
}  // namespace

maria_declare_plugin(vector_centroid)
{
  MariaDB_FUNCTION_PLUGIN,
  &descriptor,
  PLUGIN_NAME,
  PLUGIN_AUTHOR,
  PLUGIN_DESCRIPTION,
  PLUGIN_LICENSE,
  nullptr,
  nullptr,
  PLUGIN_HEX_VERSION,
  nullptr,
  nullptr,
  PLUGIN_VERSION,
  MariaDB_PLUGIN_MATURITY_EXPERIMENTAL
}
maria_declare_plugin_end;
