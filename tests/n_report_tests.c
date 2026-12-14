#include <nexus.h>

#define CHECK(condition) NEXUS_PROGRAM_ASSERT_ALWAYS((condition), "%s", #condition)
#define OK(call)         CHECK((call)->code == GLOBAL_NEXUS_ERROR_SUCCESS)

static boolean n_report_test_error(const NexusError *error, NexusErrorCode code) {
  while (error != NULL) {
    if (error->code == code) {
      return TRUE;
    }

    error = error->contained_error;
  }

  return FALSE;
}

static NexusError *n_report_test_custom(const NexusReport *report, const void *context, NexusReportWriter *writer) {
  uint_large index;
  boolean    found = FALSE;

  (void)context;

  for (index = 1U; index <= nexus_report_element_count_get(report); index++) {
    NexusReportElementView element;

    CHECK(nexus_report_element_get(report, index, &element));

    if (element.content.kind == NREK_FIELD && nexus_strings_string_equals(element.content.key, "memory")) {
      const NexusReportValue *value = &element.content.values[0];
      char                    encoded[128];
      NexusStringFormatResult result;

      CHECK(value->type == NRVT_UINT64 && value->data.unsigned_value == 1048576U);
      CHECK(value->unit.basis == NRUB_BYTES && value->format.notation == NREN_IEC);
      result = nexus_strings_string_format_with_truncation(encoded, NEXUS_SIZEOF(encoded), "{\"memory\":%llu}", value->data.unsigned_value);
      CHECK(!result.truncated);
      found = TRUE;
      OK(nexus_report_writer_write(writer, (const byte *)encoded, result.written_length));
    }
  }

  CHECK(found);

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

static NexusError *n_report_test_format(const NexusReportValue *value, NexusReportWriter *writer, void *user_data) {
  (void)user_data;
  CHECK(value->type == NRVT_UINT64 && value->data.unsigned_value == 7U);

  return nexus_report_writer_write(writer, (const byte *)"custom\033[31m", 11U);
}

static uint32 n_report_test_width(uint32 codepoint, void *user_data) {
  (void)user_data;

  return codepoint >= 0x4E00U && codepoint <= 0x9FFFU ? 2U : 1U;
}

typedef struct NReportTestWriter {
  NexusStringBuilder text;
  uint_large         maximum;
} NReportTestWriter;

static NexusError *n_report_test_write_fail(const byte *bytes, uint_large size, void *user_data) {
  NReportTestWriter *state = (NReportTestWriter *)user_data;
  uint_large         part  = state->maximum - state->text.length;

  if (part > size) {
    part = size;
  }

  OK(nexus_strings_string_builder_append_bytes(&state->text, bytes, part));

  return part == size ? NEXUS_PROGRAM_ERROR_SUCCESS()
                      : NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_OUTPUT, "Deliberately partial destination");
}

int main(void) {
  NexusReportBuilder          *builder      = nexus_report_builder_create(NULL);
  NexusReport                 *report       = NULL;
  NexusReport                 *other        = NULL;
  NexusStringBuilder           plain        = nexus_strings_string_builder_create_growable(64U);
  NexusStringBuilder           custom       = nexus_strings_string_builder_create_growable(64U);
  NexusReportTextOptions       text_options = nexus_report_text_options_default();
  NexusReportTheme             theme        = nexus_report_theme_ansi();
  NexusReportColumnDescriptor  columns[2];
  NexusReportValue             values[2];
  NexusReportElementDescriptor descriptor;
  NexusReportElementID         series;
  NexusReportElementView       view;
  NexusReportPoint             point;
  NexusError                  *error;
  char                         owned[]          = "mutable";
  char                         fixed_buffer[16] = "prefix";
  NexusStringBuilder           fixed            = nexus_strings_string_builder_create_fixed(fixed_buffer, NEXUS_SIZEOF(fixed_buffer));
  NReportTestWriter            partial;
  NexusReportWriter            writer;
  uint32                       index;

  OK(nexus_report_section_begin(builder, "benchmark", "Memory Allocator Benchmark"));
  OK(nexus_report_description(builder, "Comparative analysis\nAll quantities retain original numerical values."));
  OK(nexus_report_field(builder, "memory", nexus_report_value_bytes(1048576U)));
  OK(nexus_report_field(builder, "duration", nexus_report_value_duration(1500000.0)));
  OK(nexus_report_field(builder, "rate", nexus_report_value_byte_rate(2048.0)));
  OK(nexus_report_field(builder, "label", nexus_report_value_text(owned)));
  owned[0]                  = 'X';
  values[0]                 = nexus_report_value_real64(0.9825);
  values[0].format.notation = NREN_PERCENTAGE;
  values[0].style.precision = 2U;
  OK(nexus_report_field(builder, "ratio", values[0]));
  values[0]                 = nexus_report_value_uint64(255U);
  values[0].format.notation = NREN_HEXADECIMAL;
  OK(nexus_report_field(builder, "hex", values[0]));
  values[0]                  = nexus_report_value_real64(1048576.0);
  values[0].unit.symbol      = "ops";
  values[0].unit.denominator = "s";
  values[0].format.notation  = NREN_SI;
  OK(nexus_report_field(builder, "throughput", values[0]));
  values[0]                 = nexus_report_value_uint64(1048576U);
  values[0].unit.symbol     = "items";
  values[0].format.notation = NREN_IEC;
  values[0].style.precision = 1U;
  OK(nexus_report_field(builder, "binary-unit", values[0]));
  values[0]                 = nexus_report_value_bytes(1048576U);
  values[0].style.precision = 4U;
  OK(nexus_report_field(builder, "byte-precision", values[0]));
  values[0]                 = nexus_report_value_duration(1250000.0);
  values[0].style.precision = 1U;
  values[0].unit.symbol     = "sec";
  OK(nexus_report_field(builder, "duration-precision", values[0]));
  values[0]                 = nexus_report_value_real64(1.2345678901234567);
  values[0].format.notation = NREN_EXACT;
  OK(nexus_report_field(builder, "exact-real", values[0]));
  values[0]               = nexus_report_value_uint64(7U);
  values[0].format.custom = n_report_test_format;
  OK(nexus_report_field(builder, "custom-value", values[0]));
  columns[0]         = nexus_report_column_make("name", "Allocator", NRVT_STRING);
  columns[1]         = nexus_report_column_make("latency", "Latency", NRVT_REAL64);
  columns[1].scaling = NRSP_COLUMN;
  columns[1].group   = "Distribution";
  OK(nexus_report_table_begin_columns(builder, columns, 2U));
  values[0] = nexus_report_value_text("Pool");
  values[1] = nexus_report_value_duration(1000.0);
  OK(nexus_report_table_row(builder, values, 2U));
  values[0] = nexus_report_value_text("Arena");
  values[1] = nexus_report_value_duration(1000000.0);
  OK(nexus_report_table_row(builder, values, 2U));
  values[1] = nexus_report_value_text("wrong type");
  error     = nexus_report_table_row(builder, values, 2U);
  CHECK(error->code == GLOBAL_NEXUS_REPORT_ERROR_INVALID);
  values[1] = nexus_report_value_null();
  OK(nexus_report_table_row(builder, values, 2U));
  OK(nexus_report_table_end(builder));
  nexus_memory_bytes_clear(&descriptor, NEXUS_SIZEOF(descriptor));
  point.coordinate       = nexus_report_value_real64(1.0);
  point.value            = nexus_report_value_real64(2.0);
  point.lower            = nexus_report_value_real64(1.5);
  point.upper            = nexus_report_value_real64(2.5);
  descriptor.kind        = NREK_SERIES;
  descriptor.key         = "samples";
  descriptor.text        = "Latency confidence intervals";
  descriptor.semantic    = "confidence-intervals";
  descriptor.points      = &point;
  descriptor.point_count = 1U;
  OK(nexus_report_element_add(builder, &descriptor, &series));
  point.value.data.real_value = 99.0;
  error                       = nexus_report_builder_finalize(builder, &report);
  CHECK(error->code == GLOBAL_NEXUS_REPORT_ERROR_STATE && report == NULL);
  OK(nexus_report_section_end(builder));
  OK(nexus_report_builder_finalize(builder, &report));
  CHECK(nexus_report_element_get(report, series, &view));
  CHECK(view.content.points[0].value.data.real_value == 2.0);
  OK(nexus_report_render_to_string(report, NULL, NULL, &plain));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.00MiB"));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.500 ms"));
  CHECK(nexus_strings_string_contains(plain.buffer, "2.00KiB/s"));
  CHECK(nexus_strings_string_contains(plain.buffer, "mutable"));
  CHECK(nexus_strings_string_contains(plain.buffer, "98.25%"));
  CHECK(nexus_strings_string_contains(plain.buffer, "0xFF"));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.049Mops/s"));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.0Miitems"));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.0000MiB"));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.3msec"));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.2345678901234567"));
  CHECK(nexus_strings_string_contains(plain.buffer, "custom\\x1b[31m"));
  CHECK(nexus_strings_string_contains(plain.buffer, "0.001ms"));
  CHECK(nexus_strings_string_contains(plain.buffer, "1.000ms"));
  CHECK(nexus_strings_string_contains(plain.buffer, "unavailable"));
  CHECK(!nexus_strings_string_contains(plain.buffer, "\033"));
  OK(nexus_report_render_to_string(report, n_report_test_custom, NULL, &custom));
  CHECK(nexus_strings_string_equals(custom.buffer, "{\"memory\":1048576}"));
  OK(nexus_strings_string_builder_append(&fixed, "prefix"));
  error = nexus_report_render_to_string(report, NULL, NULL, &fixed);
  CHECK(error->code != GLOBAL_NEXUS_ERROR_SUCCESS && nexus_strings_string_equals(fixed.buffer, "prefix"));
  partial.text       = nexus_strings_string_builder_create_growable(32U);
  partial.maximum    = 10U;
  writer.write       = n_report_test_write_fail;
  writer.transaction = NULL;
  writer.user_data   = &partial;
  error              = nexus_report_render(report, NULL, NULL, &writer);
  CHECK(n_report_test_error(error, GLOBAL_NEXUS_REPORT_ERROR_OUTPUT));
  CHECK(partial.text.length == 10U);
  nexus_strings_string_builder_destroy(&partial.text);
  nexus_report_builder_reset(builder);
  OK(nexus_report_field(builder, "new", nexus_report_value_boolean(TRUE)));
  OK(nexus_report_builder_finalize(builder, &other));
  nexus_report_destroy(other);
  nexus_strings_string_builder_reset(&custom);
  OK(nexus_report_render_to_string(report, n_report_test_custom, NULL, &custom));
  nexus_report_destroy(report);

  /* Width belongs to the renderer; original UTF-8 and numeric values stay in the model. */
  nexus_report_builder_reset(builder);
  columns[0]               = nexus_report_column_make("unicode", "Text", NRVT_STRING);
  columns[0].maximum_width = 5U;
  columns[1]               = nexus_report_column_make("value", "Value", NRVT_UINT64);
  OK(nexus_report_table_begin_columns(builder, columns, 2U));
  values[0]            = nexus_report_value_text("一一一");
  values[0].style.tone = NRT_POSITIVE;
  values[1]            = nexus_report_value_uint64(UINT64_MAX_VAL);
  OK(nexus_report_table_row(builder, values, 2U));
  values[0] = nexus_report_value_text("\033[31munsafe");
  OK(nexus_report_table_row(builder, values, 2U));
  OK(nexus_report_table_end(builder));
  OK(nexus_report_builder_finalize(builder, &report));
  text_options.theme         = &theme;
  text_options.display_width = n_report_test_width;
  nexus_strings_string_builder_reset(&plain);
  OK(nexus_report_render_to_string(report, NULL, &text_options, &plain));
  CHECK(nexus_strings_string_contains(plain.buffer, "\033[32m一...\033[0m"));
  CHECK(nexus_strings_string_contains(plain.buffer, "18446744073709551615"));
  CHECK(!nexus_strings_string_contains(plain.buffer, "\033[31munsafe"));
  nexus_report_destroy(report);

  /* Configurable column counts replace the former fixed ceiling. */
  nexus_report_builder_reset(builder);
  {
    NexusReportColumnDescriptor many[32];
    NexusReportValue            row[32];

    for (index = 0U; index < 32U; index++) {
      many[index]          = nexus_report_column_make("key", "x", NRVT_UINT64);
      many[index].optional = index > 1U;
      many[index].priority = index;
      row[index]           = nexus_report_value_uint64(index);
    }

    OK(nexus_report_table_begin_columns(builder, many, 32U));
    OK(nexus_report_table_row(builder, row, 32U));
    OK(nexus_report_table_end(builder));
  }

  OK(nexus_report_builder_finalize(builder, &report));
  text_options       = nexus_report_text_options_default();
  text_options.width = 20U;
  nexus_strings_string_builder_reset(&plain);
  OK(nexus_report_render_to_string(report, NULL, &text_options, &plain));
  nexus_report_destroy(report);
  nexus_report_builder_destroy(builder);
  {
    NexusReportConfiguration limits = nexus_report_configuration_default();

    limits.element_limit = 1U;
    builder              = nexus_report_builder_create(&limits);
    OK(nexus_report_field(builder, "one", nexus_report_value_int64(-1)));
    error = nexus_report_field(builder, "two", nexus_report_value_int64(-2));
    CHECK(error->code == GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED);
    OK(nexus_report_builder_finalize(builder, &report));
    CHECK(nexus_report_element_count_get(report) == 1U);
    nexus_report_destroy(report);
    nexus_report_builder_destroy(builder);
  }

  {
    NexusReportConfiguration limits = nexus_report_configuration_default();

    limits.text_byte_limit = 16U;
    builder                = nexus_report_builder_create(&limits);
    error                  = nexus_report_field(builder, "x", nexus_report_value_text("too much retained textual content"));
    CHECK(n_report_test_error(error, GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED));
    values[0]                 = nexus_report_value_uint64(1U);
    values[0].unit.multiplier = -1.0;
    error                     = nexus_report_field(builder, "x", values[0]);
    CHECK(n_report_test_error(error, GLOBAL_NEXUS_REPORT_ERROR_INVALID));
    OK(nexus_report_builder_finalize(builder, &report));
    CHECK(nexus_report_element_count_get(report) == 0U);
    nexus_report_destroy(report);
    nexus_report_builder_destroy(builder);
  }

  nexus_strings_string_builder_destroy(&plain);
  nexus_strings_string_builder_destroy(&custom);

  return 0;
}
