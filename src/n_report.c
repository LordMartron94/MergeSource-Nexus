#include "../nexus.h"

#define N_REPORT_TRY(call)                                                                                                                           \
  do {                                                                                                                                               \
    NexusError *report_error = (call);                                                                                                               \
    if (report_error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {                                                                                          \
      return NEXUS_PROGRAM_ERRORS_FORWARD(report_error);                                                                                             \
    }                                                                                                                                                \
  } while (0)

typedef struct NReportNode {
  NexusReportElementView view;
  NexusReportElementID   last_child;
  uint32                 children;
  uint32                 ordinal;
} NReportNode;

struct NexusReport {
  NexusReportConfiguration configuration;
  NexusDataArena           arena;
  NexusDataList           *elements;
  NexusReportElementID     first_child;
  NexusReportElementID     last_child;
  uint_large               values;
  uint_large               text_bytes;
  boolean                  finalized;
};

struct NexusReportBuilder {
  NexusReportConfiguration configuration;
  NexusReport             *report;
  NexusDataList           *scopes;
  NexusReportElementID     parent;
  NexusReportElementID     table;
};

NexusReportValue nexus_report_value_null(void) {
  NexusReportValue value;

  nexus_memory_bytes_clear(&value, NEXUS_SIZEOF(value));
  value.type             = NRVT_NULL;
  value.unit.symbol      = "";
  value.unit.denominator = "";
  value.unit.multiplier  = 1.0;
  value.unit.basis       = NRUB_GENERIC;
  value.format.notation  = NREN_AUTO;
  value.format.prefix    = "";
  value.style.precision  = 3U;

  return value;
}

NexusReportValue nexus_report_value_boolean(boolean number) {
  NexusReportValue value = nexus_report_value_null();

  value.type               = NRVT_BOOLEAN;
  value.data.boolean_value = number;

  return value;
}

NexusReportValue nexus_report_value_int64(int64 number) {
  NexusReportValue value = nexus_report_value_null();

  value.type              = NRVT_INT64;
  value.data.signed_value = number;
  value.format.notation   = NREN_EXACT;

  return value;
}

NexusReportValue nexus_report_value_uint64(uint64 number) {
  NexusReportValue value = nexus_report_value_null();

  value.type                = NRVT_UINT64;
  value.data.unsigned_value = number;
  value.format.notation     = NREN_EXACT;

  return value;
}

NexusReportValue nexus_report_value_real64(real64 number) {
  NexusReportValue value = nexus_report_value_null();

  value.type            = NRVT_REAL64;
  value.data.real_value = number;
  value.format.notation = NREN_DECIMAL;

  return value;
}

NexusReportValue nexus_report_value_text(const char *text) {
  NexusReportValue value = nexus_report_value_null();

  NEXUS_PROGRAM_PRECONDITION(text != NULL, "report text must not be NULL");
  value.type      = NRVT_STRING;
  value.data.text = text;

  return value;
}

NexusReportValue nexus_report_value_count(uint64 number) {
  NexusReportValue value = nexus_report_value_uint64(number);

  value.format.notation = NREN_SI;

  return value;
}

NexusReportValue nexus_report_value_bytes(uint64 number) {
  NexusReportValue value = nexus_report_value_uint64(number);

  value.unit.symbol     = "B";
  value.unit.basis      = NRUB_BYTES;
  value.format.notation = NREN_IEC;
  value.style.precision = 2U;

  return value;
}

NexusReportValue nexus_report_value_duration(real64 nanoseconds) {
  NexusReportValue value = nexus_report_value_real64(nanoseconds);

  value.unit.symbol     = "s";
  value.unit.basis      = NRUB_SECONDS;
  value.unit.multiplier = 1.0e-9;
  value.format.notation = NREN_AUTO;

  return value;
}

NexusReportValue nexus_report_value_byte_rate(real64 rate) {
  NexusReportValue value = nexus_report_value_real64(rate);

  value.unit.symbol      = "B";
  value.unit.denominator = "s";
  value.unit.basis       = NRUB_BYTES;
  value.format.notation  = NREN_IEC;
  value.style.precision  = 2U;

  return value;
}

NexusReportColumnDescriptor nexus_report_column_make(const char *key, const char *heading, NexusReportValueType expected_type) {
  NexusReportColumnDescriptor column;

  nexus_memory_bytes_clear(&column, NEXUS_SIZEOF(column));
  column.key             = key;
  column.heading         = heading;
  column.group           = "";
  column.missing_text    = "unavailable";
  column.expected_type   = expected_type;
  column.format.notation = NREN_INHERIT;
  column.style.precision = UINT32_MAX_VAL;
  column.visible         = TRUE;

  return column;
}

NexusReportConfiguration nexus_report_configuration_default(void) {
  NexusReportConfiguration configuration;

  configuration.element_limit   = 100000U;
  configuration.value_limit     = 1000000U;
  configuration.text_byte_limit = (uint_large)16U * 1024U * 1024U;
  configuration.column_limit    = 1024U;
  configuration.row_limit       = 65536U;

  return configuration;
}

static NexusReport *n_report_create(NexusReportConfiguration configuration) {
  NexusReport *report = (NexusReport *)nexus_memory_allocate(NEXUS_SIZEOF(*report));

  nexus_memory_bytes_clear(report, NEXUS_SIZEOF(*report));
  report->configuration = configuration;
  nexus_data_arena_initialize(&report->arena);
  report->elements = nexus_data_list_create(NEXUS_SIZEOF(NReportNode), 32U);

  return report;
}

NexusReportBuilder *nexus_report_builder_create(const NexusReportConfiguration *configuration) {
  NexusReportBuilder      *builder;
  NexusReportConfiguration selected = configuration == NULL ? nexus_report_configuration_default() : *configuration;

  uint_large columns = selected.column_limit;

  NEXUS_PROGRAM_PRECONDITION(selected.value_limit <= UINT_LARGE_MAX_VAL / NEXUS_SIZEOF(NexusReportValue) &&
                                 selected.element_limit <= UINT_LARGE_MAX_VAL / NEXUS_SIZEOF(NReportNode) &&
                                 columns <= UINT_LARGE_MAX_VAL / NEXUS_SIZEOF(NexusReportColumnDescriptor),
                             "report budgets exceed address space");
  NEXUS_PROGRAM_PRECONDITION(selected.element_limit > 0U && selected.value_limit > 0U && selected.text_byte_limit > 0U &&
                                 selected.column_limit > 0U && selected.row_limit > 0U,
                             "report budgets must be positive");
  builder                = (NexusReportBuilder *)nexus_memory_allocate(NEXUS_SIZEOF(*builder));
  builder->configuration = selected;
  builder->report        = n_report_create(selected);
  builder->scopes        = nexus_data_list_create(NEXUS_SIZEOF(NexusReportElementID), 8U);
  builder->parent        = 0U;
  builder->table         = 0U;

  return builder;
}

void nexus_report_destroy(NexusReport *report) {
  NEXUS_PROGRAM_PRECONDITION(report != NULL, "report must not be NULL");
  nexus_data_arena_release(&report->arena);
  nexus_data_list_destroy(report->elements);
  nexus_memory_deallocate(report);
}

void nexus_report_builder_destroy(NexusReportBuilder *builder) {
  NEXUS_PROGRAM_PRECONDITION(builder != NULL, "report builder must not be NULL");

  if (builder->report != NULL) {
    nexus_report_destroy(builder->report);
  }

  nexus_data_list_destroy(builder->scopes);
  nexus_memory_deallocate(builder);
}

void nexus_report_builder_reset(NexusReportBuilder *builder) {
  NEXUS_PROGRAM_PRECONDITION(builder != NULL, "report builder must not be NULL");

  if (builder->report != NULL) {
    nexus_report_destroy(builder->report);
  }

  builder->report = n_report_create(builder->configuration);
  builder->parent = 0U;
  builder->table  = 0U;
  nexus_data_list_clear(builder->scopes);
}

/* Summary: counts all retained text before publishing or allocating an element. */
static boolean n_report_text_budget(const char *text, uint_large limit, uint_large *total) {
  uint_large size;

  if (text == NULL) {
    return TRUE;
  }

  size = nexus_strings_string_length_get(text);

  if (size >= limit - *total) {
    return FALSE;
  }

  *total += size + 1U;

  return TRUE;
}

static NexusError *n_report_value_budget(const NexusReportValue *value, uint_large limit, uint_large *total) {
  if (value->type < NRVT_NULL || value->type >= NRVT_ANY || value->unit.multiplier <= 0.0 || !nexus_real_is_finite(value->unit.multiplier) ||
      value->format.scale < 0.0 || !nexus_real_is_finite(value->format.scale) || (value->type == NRVT_STRING && value->data.text == NULL) ||
      value->unit.basis < NRUB_GENERIC || value->unit.basis > NRUB_SECONDS || value->format.notation <= NREN_INHERIT ||
      value->format.notation > NREN_PERCENTAGE || value->style.tone < NRT_NORMAL || value->style.tone > NRT_NEGATIVE ||
      value->style.alignment < NRA_AUTO || value->style.alignment > NRA_CENTER) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Invalid report value metadata");
  }

  if ((value->type == NRVT_STRING && !n_report_text_budget(value->data.text, limit, total)) ||
      !n_report_text_budget(value->unit.symbol, limit, total) || !n_report_text_budget(value->unit.denominator, limit, total) ||
      !n_report_text_budget(value->format.prefix, limit, total)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, "Report value text exceeds budget");
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

static const char *n_report_text_own(NexusReport *report, const char *text) {
  return text == NULL ? NULL : nexus_data_arena_text_copy(&report->arena, text, nexus_strings_string_length_get(text));
}

static NexusReportValue n_report_value_own(NexusReport *report, const NexusReportValue *source) {
  NexusReportValue value = *source;

  if (value.type == NRVT_STRING) {
    value.data.text = n_report_text_own(report, value.data.text);
  }

  value.unit.symbol      = n_report_text_own(report, value.unit.symbol);
  value.unit.denominator = n_report_text_own(report, value.unit.denominator);
  value.format.prefix    = n_report_text_own(report, value.format.prefix);

  return value;
}

NexusError *nexus_report_element_add(NexusReportBuilder *builder, const NexusReportElementDescriptor *descriptor, NexusReportElementID *out_id) {
  NexusReport *report;
  NReportNode  node;
  NReportNode *parent = NULL;
  uint_large   text;
  uint_large   values;
  uint_large   index;
  uint_large   count;

  NEXUS_PROGRAM_PRECONDITION(builder != NULL && descriptor != NULL, "report builder and descriptor are required");
  report = builder->report;

  if (report == NULL) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_STATE, "Report builder has been finalized");
  }

  count = nexus_data_list_length_get(report->elements);

  if (descriptor->kind < NREK_SECTION || descriptor->kind > NREK_SEPARATOR || descriptor->parent > count ||
      (descriptor->value_count != 0U && descriptor->values == NULL) || (descriptor->column_count != 0U && descriptor->columns == NULL) ||
      (descriptor->point_count != 0U && descriptor->points == NULL) || (descriptor->kind == NREK_FIELD && descriptor->value_count != 1U) ||
      (descriptor->kind == NREK_TABLE && descriptor->column_count == 0U)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Invalid report element");
  }

  if (descriptor->parent != 0U) {
    NexusReportElementKind kind;

    parent = (NReportNode *)nexus_data_list_at(report->elements, descriptor->parent - 1U);
    kind   = parent->view.content.kind;

    if (kind != NREK_SECTION && kind != NREK_FIELD_GROUP && kind != NREK_TABLE && kind != NREK_LIST && kind != NREK_ITEM) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Report parent is not a container");
    }
  }

  if (descriptor->kind == NREK_ROW) {
    if (parent == NULL || parent->view.content.kind != NREK_TABLE || descriptor->value_count != parent->view.content.column_count) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Report row does not match its table");
    }

    if (parent->children >= report->configuration.row_limit) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, "Report table exceeds row budget");
    }

    for (index = 0U; index < descriptor->value_count; index++) {
      NexusReportValueType expected = parent->view.content.columns[index].expected_type;

      if (descriptor->values[index].type != NRVT_NULL && expected != NRVT_ANY && expected != descriptor->values[index].type) {
        return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Report cell has an unexpected storage type");
      }
    }
  } else if (parent != NULL && parent->view.content.kind == NREK_TABLE) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Tables contain rows only");
  }

  if (count >= report->configuration.element_limit || descriptor->column_count > report->configuration.column_limit ||
      descriptor->value_count > report->configuration.value_limit - report->values ||
      descriptor->point_count > (report->configuration.value_limit - report->values - descriptor->value_count) / 4U) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, "Report model exceeds resource budget");
  }

  values = descriptor->value_count + (descriptor->point_count * 4U);
  text   = report->text_bytes;

  if (!n_report_text_budget(descriptor->key, report->configuration.text_byte_limit, &text) ||
      !n_report_text_budget(descriptor->text, report->configuration.text_byte_limit, &text) ||
      !n_report_text_budget(descriptor->semantic, report->configuration.text_byte_limit, &text)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, "Report text exceeds budget");
  }

  for (index = 0U; index < descriptor->value_count; index++) {
    N_REPORT_TRY(n_report_value_budget(&descriptor->values[index], report->configuration.text_byte_limit, &text));
  }

  for (index = 0U; index < descriptor->column_count; index++) {
    const NexusReportColumnDescriptor *column = &descriptor->columns[index];

    if (column->key == NULL || column->heading == NULL || column->expected_type < NRVT_NULL || column->expected_type > NRVT_ANY ||
        (column->maximum_width != 0U && column->maximum_width < column->minimum_width) || column->format.notation < NREN_INHERIT ||
        column->format.notation > NREN_PERCENTAGE || column->format.scale < 0.0 || !nexus_real_is_finite(column->format.scale) ||
        (column->unit.symbol != NULL && (column->unit.multiplier <= 0.0 || !nexus_real_is_finite(column->unit.multiplier) ||
                                         column->unit.basis < NRUB_GENERIC || column->unit.basis > NRUB_SECONDS)) ||
        column->style.tone < NRT_NORMAL || column->style.tone > NRT_NEGATIVE || column->style.alignment < NRA_AUTO ||
        column->style.alignment > NRA_CENTER || column->wrapping < NRW_TRUNCATE || column->wrapping > NRW_PRESERVE ||
        column->scaling < NRSP_INDIVIDUAL || column->scaling > NRSP_COLUMN) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Invalid report column");
    }

    if (!n_report_text_budget(column->key, report->configuration.text_byte_limit, &text) ||
        !n_report_text_budget(column->heading, report->configuration.text_byte_limit, &text) ||
        !n_report_text_budget(column->group, report->configuration.text_byte_limit, &text) ||
        !n_report_text_budget(column->missing_text, report->configuration.text_byte_limit, &text) ||
        !n_report_text_budget(column->unit.symbol, report->configuration.text_byte_limit, &text) ||
        !n_report_text_budget(column->unit.denominator, report->configuration.text_byte_limit, &text) ||
        !n_report_text_budget(column->format.prefix, report->configuration.text_byte_limit, &text)) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, "Report column text exceeds budget");
    }
  }

  for (index = 0U; index < descriptor->point_count; index++) {
    const NexusReportPoint *point = &descriptor->points[index];

    N_REPORT_TRY(n_report_value_budget(&point->coordinate, report->configuration.text_byte_limit, &text));
    N_REPORT_TRY(n_report_value_budget(&point->value, report->configuration.text_byte_limit, &text));
    N_REPORT_TRY(n_report_value_budget(&point->lower, report->configuration.text_byte_limit, &text));
    N_REPORT_TRY(n_report_value_budget(&point->upper, report->configuration.text_byte_limit, &text));
  }

  nexus_memory_bytes_clear(&node, NEXUS_SIZEOF(node));
  node.view.content          = *descriptor;
  node.view.id               = count + 1U;
  node.ordinal               = parent == NULL ? 1U : parent->children + 1U;
  node.view.content.key      = n_report_text_own(report, descriptor->key);
  node.view.content.text     = n_report_text_own(report, descriptor->text);
  node.view.content.semantic = n_report_text_own(report, descriptor->semantic);

  if (descriptor->value_count != 0U) {
    NexusReportValue *owned = (NexusReportValue *)nexus_data_arena_allocate(&report->arena, descriptor->value_count * NEXUS_SIZEOF(*owned));

    for (index = 0U; index < descriptor->value_count; index++) {
      owned[index] = n_report_value_own(report, &descriptor->values[index]);
    }

    node.view.content.values = owned;
  }

  if (descriptor->column_count != 0U) {
    NexusReportColumnDescriptor *owned =
        (NexusReportColumnDescriptor *)nexus_data_arena_allocate(&report->arena, (uint_large)descriptor->column_count * NEXUS_SIZEOF(*owned));

    for (index = 0U; index < descriptor->column_count; index++) {
      owned[index]                  = descriptor->columns[index];
      owned[index].key              = n_report_text_own(report, owned[index].key);
      owned[index].heading          = n_report_text_own(report, owned[index].heading);
      owned[index].group            = n_report_text_own(report, owned[index].group);
      owned[index].missing_text     = n_report_text_own(report, owned[index].missing_text);
      owned[index].unit.symbol      = n_report_text_own(report, owned[index].unit.symbol);
      owned[index].unit.denominator = n_report_text_own(report, owned[index].unit.denominator);
      owned[index].format.prefix    = n_report_text_own(report, owned[index].format.prefix);
    }

    node.view.content.columns = owned;
  }

  if (descriptor->point_count != 0U) {
    NexusReportPoint *owned = (NexusReportPoint *)nexus_data_arena_allocate(&report->arena, descriptor->point_count * NEXUS_SIZEOF(*owned));

    for (index = 0U; index < descriptor->point_count; index++) {
      owned[index].coordinate = n_report_value_own(report, &descriptor->points[index].coordinate);
      owned[index].value      = n_report_value_own(report, &descriptor->points[index].value);
      owned[index].lower      = n_report_value_own(report, &descriptor->points[index].lower);
      owned[index].upper      = n_report_value_own(report, &descriptor->points[index].upper);
    }

    node.view.content.points = owned;
  }

  (void)nexus_data_list_append(report->elements, &node);

  if (descriptor->parent == 0U) {
    if (report->last_child != 0U) {
      ((NReportNode *)nexus_data_list_at(report->elements, report->last_child - 1U))->view.next_sibling = node.view.id;
    } else {
      report->first_child = node.view.id;
    }

    report->last_child = node.view.id;
  } else {
    parent = (NReportNode *)nexus_data_list_at(report->elements, descriptor->parent - 1U);

    if (parent->last_child != 0U) {
      ((NReportNode *)nexus_data_list_at(report->elements, parent->last_child - 1U))->view.next_sibling = node.view.id;
    } else {
      parent->view.first_child = node.view.id;
    }

    parent->last_child = node.view.id;
    parent->children++;
  }

  report->text_bytes = text;
  report->values += values;

  if (out_id != NULL) {
    *out_id = node.view.id;
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_report_builder_finalize(NexusReportBuilder *builder, NexusReport **out_report) {
  NEXUS_PROGRAM_PRECONDITION(builder != NULL && out_report != NULL, "builder and output are required");

  if (builder->report == NULL || builder->table != 0U || nexus_data_list_length_get(builder->scopes) != 0U) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_STATE, "Report has open scopes or was finalized");
  }

  builder->report->finalized = TRUE;
  *out_report                = builder->report;
  builder->report            = NULL;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

uint_large nexus_report_element_count_get(const NexusReport *report) {
  NEXUS_PROGRAM_PRECONDITION(report != NULL, "report must not be NULL");

  return nexus_data_list_length_get(report->elements);
}

boolean nexus_report_element_get(const NexusReport *report, NexusReportElementID id, NexusReportElementView *out_element) {
  NEXUS_PROGRAM_PRECONDITION(report != NULL && out_element != NULL, "report and output are required");

  if (id == 0U || id > nexus_data_list_length_get(report->elements)) {
    return FALSE;
  }

  *out_element = ((const NReportNode *)nexus_data_list_at_const(report->elements, id - 1U))->view;

  return TRUE;
}

static NexusReportElementDescriptor n_report_descriptor(NexusReportBuilder *builder, NexusReportElementKind kind, const char *text) {
  NexusReportElementDescriptor descriptor;

  nexus_memory_bytes_clear(&descriptor, NEXUS_SIZEOF(descriptor));
  NEXUS_PROGRAM_PRECONDITION(builder != NULL, "report builder must not be NULL");
  descriptor.parent          = builder->parent;
  descriptor.kind            = kind;
  descriptor.text            = text;
  descriptor.style.precision = 3U;

  return descriptor;
}

NexusError *nexus_report_section_begin(NexusReportBuilder *builder, const char *key, const char *title) {
  NexusReportElementDescriptor descriptor = n_report_descriptor(builder, NREK_SECTION, title);
  NexusReportElementID         id;

  descriptor.key = key;
  N_REPORT_TRY(nexus_report_element_add(builder, &descriptor, &id));
  (void)nexus_data_list_append(builder->scopes, &builder->parent);
  builder->parent = id;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_report_section_end(NexusReportBuilder *builder) {
  NEXUS_PROGRAM_PRECONDITION(builder != NULL, "builder must not be NULL");

  if (builder->table != 0U || !nexus_data_list_pop(builder->scopes, &builder->parent)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_STATE, "Report section is not open or contains an open table");
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_report_title(NexusReportBuilder *builder, uint32 level, const char *text) {
  NexusReportElementDescriptor descriptor = n_report_descriptor(builder, NREK_SECTION, text);

  NEXUS_PROGRAM_PRECONDITION(level > 0U, "report title level must be positive");
  descriptor.semantic        = "heading";
  descriptor.style.precision = level;

  return nexus_report_element_add(builder, &descriptor, NULL);
}

NexusError *nexus_report_description(NexusReportBuilder *builder, const char *text) {
  NexusReportElementDescriptor descriptor = n_report_descriptor(builder, NREK_PARAGRAPH, text);

  return nexus_report_element_add(builder, &descriptor, NULL);
}

NexusError *nexus_report_literal(NexusReportBuilder *builder, const char *text) {
  NexusReportElementDescriptor descriptor = n_report_descriptor(builder, NREK_LITERAL, text);

  return nexus_report_element_add(builder, &descriptor, NULL);
}

NexusError *nexus_report_field(NexusReportBuilder *builder, const char *label, NexusReportValue value) {
  NexusReportElementDescriptor descriptor = n_report_descriptor(builder, NREK_FIELD, label);

  descriptor.key         = label;
  descriptor.values      = &value;
  descriptor.value_count = 1U;

  return nexus_report_element_add(builder, &descriptor, NULL);
}

NexusError *nexus_report_table_begin_columns(NexusReportBuilder *builder, const NexusReportColumnDescriptor *columns, uint32 count) {
  NexusReportElementDescriptor descriptor = n_report_descriptor(builder, NREK_TABLE, NULL);

  if (builder->table != 0U) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_STATE, "Report table is already open");
  }

  if (count == 0U) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_INVALID, "Report table must have columns");
  }

  descriptor.columns      = columns;
  descriptor.column_count = count;

  return nexus_report_element_add(builder, &descriptor, &builder->table);
}

NexusError *nexus_report_table_begin(NexusReportBuilder *builder, const char *const *headings, uint32 count) {
  NexusReportColumnDescriptor *columns;
  uint32                       index;
  NexusError                  *error;

  NEXUS_PROGRAM_PRECONDITION(builder != NULL && headings != NULL, "builder and headings are required");

  if (count == 0U || count > builder->configuration.column_limit) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, "Report column count exceeds budget");
  }

  columns = (NexusReportColumnDescriptor *)nexus_memory_allocate((uint_large)count * NEXUS_SIZEOF(*columns));

  for (index = 0U; index < count; index++) {
    columns[index] = nexus_report_column_make(headings[index], headings[index], NRVT_ANY);
  }

  error = nexus_report_table_begin_columns(builder, columns, count);
  nexus_memory_deallocate(columns);

  return error;
}

NexusError *nexus_report_table_row(NexusReportBuilder *builder, const NexusReportValue *values, uint32 count) {
  NexusReportElementDescriptor descriptor = n_report_descriptor(builder, NREK_ROW, NULL);

  if (builder->table == 0U) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_STATE, "Report table is not open");
  }

  descriptor.parent      = builder->table;
  descriptor.values      = values;
  descriptor.value_count = count;

  return nexus_report_element_add(builder, &descriptor, NULL);
}

NexusError *nexus_report_table_end(NexusReportBuilder *builder) {
  NEXUS_PROGRAM_PRECONDITION(builder != NULL, "builder must not be NULL");

  if (builder->table == 0U) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_STATE, "Report table is not open");
  }

  builder->table = 0U;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

/* ---------------------------------------------------------------------------- */
/* OUTPUT AND SCALAR FORMATTING                                                 */
/* ---------------------------------------------------------------------------- */

typedef struct NReportStringWriter {
  NexusStringBuilder *builder;
  uint_large          checkpoint;
} NReportStringWriter;

typedef struct NReportBufferedWriter {
  NexusReportWriter *destination;
  byte               bytes[8192];
  uint_large         size;
} NReportBufferedWriter;

static NexusError *n_report_string_write(const byte *bytes, uint_large size, void *user_data) {
  NReportStringWriter *state = (NReportStringWriter *)user_data;

  return nexus_strings_string_builder_append_bytes(state->builder, bytes, size);
}

static NexusError *n_report_string_transaction(NexusReportTransactionAction action, void *user_data) {
  NReportStringWriter *state = (NReportStringWriter *)user_data;

  if (action == NRTA_BEGIN) {
    state->checkpoint = state->builder->length;
  } else if (action == NRTA_ROLLBACK) {
    state->builder->length = state->checkpoint;

    if (state->builder->buffer != NULL) {
      state->builder->buffer[state->checkpoint] = '\0';
    }
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_report_writer_write(NexusReportWriter *writer, const byte *bytes, uint_large size) {
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION(writer != NULL && writer->write != NULL && (bytes != NULL || size == 0U), "valid report writer and bytes are required");
  error = writer->write(bytes, size, writer->user_data);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return NEXUS_PROGRAM_ERRORS_WRAP(error, GLOBAL_NEXUS_REPORT_ERROR_OUTPUT, "Report writer failed");
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

static NexusError *n_report_buffered_write(const byte *bytes, uint_large size, void *user_data) {
  NReportBufferedWriter *state = (NReportBufferedWriter *)user_data;

  while (size != 0U) {
    uint_large part = NEXUS_SIZEOF(state->bytes) - state->size;

    if (part > size) {
      part = size;
    }

    nexus_memory_bytes_copy(bytes, state->bytes + state->size, part);
    state->size += part;
    bytes += part;
    size -= part;

    if (state->size == NEXUS_SIZEOF(state->bytes)) {
      N_REPORT_TRY(nexus_report_writer_write(state->destination, state->bytes, state->size));
      state->size = 0U;
    }
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_report_render(const NexusReport *report, NexusReportRenderFunc *renderer, const void *renderer_context, NexusReportWriter *writer) {
  NReportBufferedWriter buffered;
  NexusReportWriter     output;
  NexusError           *error;

  NEXUS_PROGRAM_PRECONDITION(report != NULL && writer != NULL && writer->write != NULL, "report and writer are required");

  if (!report->finalized) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_STATE, "Report must be finalized before rendering");
  }

  if (writer->transaction != NULL) {
    error = writer->transaction(NRTA_BEGIN, writer->user_data);

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      return NEXUS_PROGRAM_ERRORS_WRAP(error, GLOBAL_NEXUS_REPORT_ERROR_OUTPUT, "Report output transaction could not begin");
    }
  }

  buffered.destination = writer;
  buffered.size        = 0U;
  output.write         = n_report_buffered_write;
  output.transaction   = NULL;
  output.user_data     = &buffered;
  error                = (renderer == NULL ? nexus_report_render_plain : renderer)(report, renderer_context, &output);

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && buffered.size != 0U) {
    error = nexus_report_writer_write(writer, buffered.bytes, buffered.size);
  }

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && writer->transaction != NULL) {
    error = writer->transaction(NRTA_COMMIT, writer->user_data);

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      error = NEXUS_PROGRAM_ERRORS_WRAP(error, GLOBAL_NEXUS_REPORT_ERROR_OUTPUT, "Report output commit failed");
    }
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    const NexusError *cause;
    boolean           output_error = FALSE;

    for (cause = error; cause != NULL; cause = cause->contained_error) {
      output_error = output_error || cause->code == GLOBAL_NEXUS_REPORT_ERROR_OUTPUT;
    }

    if (writer->transaction != NULL) {
      NexusError *rollback = writer->transaction(NRTA_ROLLBACK, writer->user_data);

      if (rollback->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        return NEXUS_PROGRAM_ERRORS_WRAP(rollback, GLOBAL_NEXUS_REPORT_ERROR_OUTPUT, "Report rollback failed after a rendering/output failure");
      }
    }

    return NEXUS_PROGRAM_ERRORS_WRAP(error, output_error ? GLOBAL_NEXUS_REPORT_ERROR_OUTPUT : GLOBAL_NEXUS_REPORT_ERROR_RENDER,
                                     "Report rendering failed");
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_report_render_to_string(const NexusReport *report, NexusReportRenderFunc *renderer, const void *renderer_context,
                                          NexusStringBuilder *destination) {
  NReportStringWriter state;
  NexusReportWriter   writer;

  NEXUS_PROGRAM_PRECONDITION(destination != NULL, "report destination must not be NULL");
  state.builder      = destination;
  state.checkpoint   = 0U;
  writer.write       = n_report_string_write;
  writer.transaction = n_report_string_transaction;
  writer.user_data   = &state;

  return nexus_report_render(report, renderer, renderer_context, &writer);
}

NexusReportTextOptions nexus_report_text_options_default(void) {
  NexusReportTextOptions options;

  options.width              = 120U;
  options.column_width       = 48U;
  options.depth_limit        = 64U;
  options.theme              = NULL;
  options.display_width      = NULL;
  options.display_width_data = NULL;

  return options;
}

NexusReportTheme nexus_report_theme_ansi(void) {
  NexusReportTheme theme;

  theme.emphasis            = "\033[1m";
  theme.roles[NRT_NORMAL]   = "\033[0m";
  theme.roles[NRT_TITLE]    = "\033[36m";
  theme.roles[NRT_MUTED]    = "\033[90m";
  theme.roles[NRT_POSITIVE] = "\033[32m";
  theme.roles[NRT_WARNING]  = "\033[33m";
  theme.roles[NRT_NEGATIVE] = "\033[31m";

  return theme;
}

static NexusError *n_report_write_text(NexusReportWriter *writer, const char *text) {
  if (text == NULL) {
    return NEXUS_PROGRAM_ERROR_SUCCESS();
  }

  return nexus_report_writer_write(writer, (const byte *)text, nexus_strings_string_length_get(text));
}

static NexusError *n_report_tone(NexusReportWriter *writer, const NexusReportTextOptions *options, NexusReportTone tone) {
  if (options->theme == NULL || tone < NRT_NORMAL || tone > NRT_NEGATIVE) {
    return NEXUS_PROGRAM_ERROR_SUCCESS();
  }

  return n_report_write_text(writer, options->theme->roles[tone]);
}

static uint32 n_report_glyph_width(const NexusReportTextOptions *options, uint32 codepoint) {
  return options->display_width == NULL ? 1U : options->display_width(codepoint, options->display_width_data);
}

static uint32 n_report_width(const NexusReportTextOptions *options, const char *text) {
  uint_large size = nexus_strings_string_length_get(text);
  uint_large index;
  uint32     width = 0U;

  for (index = 0U; index < size;) {
    uint32 codepoint;

    index += nexus_strings_utf8_decode((const byte *)text + index, size - index, &codepoint);
    width += n_report_glyph_width(options, codepoint);
  }

  return width;
}

/* Summary: preserves literal line breaks only when requested, escaping data-borne terminal controls. */
static NexusError *n_report_safe_text(NexusStringBuilder *builder, const char *text, boolean multiline) {
  uint_large index;
  uint_large size;

  if (text == NULL) {
    return NEXUS_PROGRAM_ERROR_SUCCESS();
  }

  size = nexus_strings_string_length_get(text);

  for (index = 0U; index < size;) {
    uint32 codepoint;
    uint32 consumed = nexus_strings_utf8_decode((const byte *)text + index, size - index, &codepoint);

    if (consumed == 0U || consumed > size - index) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_RENDER, "Invalid UTF-8 decoder length");
    }

    if ((codepoint < 32U && !(multiline && codepoint == '\n')) || (codepoint >= 127U && codepoint < 160U) ||
        (consumed == 1U && (byte)text[index] >= 128U)) {
      N_REPORT_TRY(nexus_strings_string_builder_append_formatted(builder, "\\x%02x", (uint32)(byte)text[index]));
    } else {
      N_REPORT_TRY(nexus_strings_string_builder_append_bytes(builder, (const byte *)text + index, consumed));
    }

    index += consumed;
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

static real64 n_report_numeric(const NexusReportValue *value) {
  switch (value->type) {
  case NRVT_INT64:
    return (real64)value->data.signed_value;
  case NRVT_UINT64:
    return (real64)value->data.unsigned_value;
  case NRVT_REAL64:
    return value->data.real_value;
  case NRVT_NULL:
  case NRVT_BOOLEAN:
  case NRVT_STRING:
  case NRVT_ANY:
    return 0.0;
  }

  return 0.0;
}

static void n_report_scale(real64 magnitude, const NexusReportValue *value, real64 *scale, const char **prefix) {
  static const char *const si[]  = {"", "K", "M", "G", "T"};
  static const char *const iec[] = {"", "Ki", "Mi", "Gi", "Ti"};
  real64 base  = value->format.notation == NREN_IEC || (value->format.notation == NREN_AUTO && value->unit.basis == NRUB_BYTES) ? 1024.0 : 1000.0;
  uint32 level = 0U;

  if (value->format.scale > 0.0) {
    *scale  = value->format.scale;
    *prefix = value->format.prefix;

    return;
  }

  if (value->unit.basis == NRUB_SECONDS && (value->format.notation == NREN_AUTO || value->format.notation == NREN_SI)) {
    *scale  = 1.0e-9;
    *prefix = "n";

    if (magnitude >= 1.0) {
      *scale  = 1.0;
      *prefix = "";
    } else if (magnitude >= 1.0e-3) {
      *scale  = 1.0e-3;
      *prefix = "m";
    } else if (magnitude >= 1.0e-6) {
      *scale  = 1.0e-6;
      *prefix = "u";
    }

    return;
  }

  *scale = 1.0;

  while (magnitude >= base && level < 4U) {
    magnitude /= base;
    *scale *= base;
    level++;
  }

  *prefix = base == 1024.0 ? iec[level] : si[level];
}

static NexusError *n_report_value_format(const NexusReportValue *value, NexusStringBuilder *text) {
  char                    formatted[128];
  NexusStringFormatResult result;
  NexusReportNotation     notation = value->format.notation;
  real64                  number;
  uint32                  precision = value->style.precision > 9U ? 9U : value->style.precision;

  nexus_strings_string_builder_reset(text);

  if (value->format.custom != NULL) {
    NexusStringBuilder  raw = nexus_strings_string_builder_create_growable(128U);
    NReportStringWriter state;
    NexusReportWriter   writer;
    NexusError         *error;

    state.builder      = &raw;
    state.checkpoint   = 0U;
    writer.write       = n_report_string_write;
    writer.transaction = NULL;
    writer.user_data   = &state;
    error              = value->format.custom(value, &writer, value->format.user_data);

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
      error = n_report_safe_text(text, nexus_strings_string_builder_string_get(&raw), FALSE);
    }

    nexus_strings_string_builder_destroy(&raw);

    return error;
  }

  if (value->type == NRVT_NULL) {
    return nexus_strings_string_builder_append(text, "unavailable");
  }

  if (value->type == NRVT_STRING) {
    return n_report_safe_text(text, value->data.text, FALSE);
  }

  if (value->type == NRVT_BOOLEAN) {
    return nexus_strings_string_builder_append(text, value->data.boolean_value ? "true" : "false");
  }

  number = n_report_numeric(value) * value->unit.multiplier;

  if (notation == NREN_HEXADECIMAL && value->type != NRVT_REAL64) {
    result = nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "0x%llX",
                                                         value->type == NRVT_UINT64 ? value->data.unsigned_value : (uint64)value->data.signed_value);
  } else if (notation == NREN_PERCENTAGE) {
    result = nexus_strings_percent_format_f_real(formatted, NEXUS_SIZEOF(formatted), (f_real)(number * 100.0), precision);
  } else if (value->format.scale > 0.0) {
    result = nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%.*f%s%s", (int)precision, number / value->format.scale,
                                                         value->format.prefix == NULL ? "" : value->format.prefix,
                                                         value->unit.symbol == NULL ? "" : value->unit.symbol);
  } else if (notation == NREN_AUTO && value->unit.basis == NRUB_SECONDS && precision == 3U && value->unit.symbol != NULL &&
             nexus_strings_string_equals(value->unit.symbol, "s")) {
    uint_large required = nexus_time_duration_format_f64(formatted, NEXUS_SIZEOF(formatted), number * 1.0e9);

    if (required >= NEXUS_SIZEOF(formatted)) {
      (void)nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%.6g s", number);
    }

    N_REPORT_TRY(n_report_safe_text(text, formatted, FALSE));

    if (value->unit.denominator != NULL && value->unit.denominator[0] != '\0') {
      N_REPORT_TRY(nexus_strings_string_builder_append(text, "/"));
      N_REPORT_TRY(n_report_safe_text(text, value->unit.denominator, FALSE));
    }

    return NEXUS_PROGRAM_ERROR_SUCCESS();
  } else if ((notation == NREN_IEC || notation == NREN_AUTO) && value->unit.basis == NRUB_BYTES && precision == 2U && value->unit.symbol != NULL &&
             nexus_strings_string_equals(value->unit.symbol, "B")) {
    result = nexus_strings_bytes_format_f_real(formatted, NEXUS_SIZEOF(formatted), (f_real)number);
  } else if (notation == NREN_IEC || (notation == NREN_AUTO && (value->unit.basis == NRUB_BYTES || value->unit.basis == NRUB_SECONDS)) ||
             (notation == NREN_SI && value->unit.basis == NRUB_SECONDS)) {
    real64      scale;
    const char *prefix;

    n_report_scale(number < 0.0 ? -number : number, value, &scale, &prefix);
    result = nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%.*f%s", (int)precision, number / scale, prefix);
  } else if (notation == NREN_EXACT && value->unit.multiplier == 1.0 && value->type != NRVT_REAL64) {
    result = value->type == NRVT_UINT64
                 ? nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%llu", value->data.unsigned_value)
                 : nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%lld", value->data.signed_value);
  } else if (notation == NREN_EXACT && value->type == NRVT_REAL64) {
    /* Seventeen significant decimal digits round-trip a binary64 value. */
    result = nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%.17g", number);
  } else if (notation == NREN_SCIENTIFIC) {
    result = nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%.*e", (int)precision, number);
  } else if (notation == NREN_SI || notation == NREN_AUTO || notation == NREN_IEC) {
    result = nexus_strings_quantity_format_f_real(formatted, NEXUS_SIZEOF(formatted), (f_real)number, precision);
  } else {
    result = nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%.*f", (int)precision, number);
  }

  if (result.truncated) {
    (void)nexus_strings_string_format_with_truncation(formatted, NEXUS_SIZEOF(formatted), "%.6g", number);
  }

  N_REPORT_TRY(n_report_safe_text(text, formatted, FALSE));

  if (notation != NREN_PERCENTAGE && value->format.scale == 0.0 &&
      !((notation == NREN_IEC || notation == NREN_AUTO) && value->unit.basis == NRUB_BYTES && precision == 2U && value->unit.symbol != NULL &&
        nexus_strings_string_equals(value->unit.symbol, "B")) &&
      value->unit.symbol != NULL) {
    N_REPORT_TRY(n_report_safe_text(text, value->unit.symbol, FALSE));
  }

  if (value->unit.denominator != NULL && value->unit.denominator[0] != '\0') {
    N_REPORT_TRY(nexus_strings_string_builder_append(text, "/"));
    N_REPORT_TRY(n_report_safe_text(text, value->unit.denominator, FALSE));
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

static NexusError *n_report_indent(NexusReportWriter *writer, uint32 depth) {
  uint32 index;

  for (index = 0U; index < depth; index++) {
    N_REPORT_TRY(n_report_write_text(writer, "  "));
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

/* ---------------------------------------------------------------------------- */
/* PLAIN-TEXT LAYOUT                                                            */
/* ---------------------------------------------------------------------------- */

typedef struct NReportTextCell {
  uint_large           offset;
  uint32               width;
  NexusReportTone      tone;
  NexusReportAlignment alignment;
  boolean              emphasis;
} NReportTextCell;

typedef struct NReportTextColumn {
  uint32      width;
  boolean     visible;
  real64      scale;
  const char *prefix;
} NReportTextColumn;

static NexusReportValue n_report_column_value(const NexusReportValue *source, const NexusReportColumnDescriptor *column,
                                              const NReportTextColumn *layout) {
  NexusReportValue value = *source;

  if (column->unit.symbol != NULL) {
    value.unit = column->unit;
  }

  if (column->format.notation != NREN_INHERIT || column->format.custom != NULL || column->format.scale > 0.0) {
    NexusReportNotation previous = value.format.notation;

    value.format = column->format;

    if (value.format.notation == NREN_INHERIT) {
      value.format.notation = previous;
    }
  }

  if (column->style.precision != UINT32_MAX_VAL) {
    value.style.precision = column->style.precision;
  }

  if (column->style.alignment != NRA_AUTO) {
    value.style.alignment = column->style.alignment;
  }

  value.style.emphasis = value.style.emphasis || column->style.emphasis;

  if (column->style.tone != NRT_NORMAL) {
    value.style.tone = column->style.tone;
  }

  if (layout != NULL && layout->scale > 0.0) {
    value.format.scale  = layout->scale;
    value.format.prefix = layout->prefix;
  }

  return value;
}

static const NexusReportValue *n_report_row_values(const NexusReport *report, const NReportNode *table, const NexusReportElementID *rows,
                                                   uint_large index, NexusReportValue series_values[4], boolean *out_summary) {
  *out_summary = FALSE;

  if (table->view.content.kind == NREK_SERIES) {
    const NexusReportPoint *point = &table->view.content.points[index];

    series_values[0] = point->coordinate;
    series_values[1] = point->value;
    series_values[2] = point->lower;
    series_values[3] = point->upper;

    return series_values;
  }

  {
    const NReportNode *row = (const NReportNode *)nexus_data_list_at_const(report->elements, rows[index] - 1U);

    *out_summary = row->view.content.summary;

    return row->view.content.values;
  }
}

/* Summary: locates a display-width-bounded UTF-8 prefix without splitting a codepoint. */
static uint_large n_report_prefix(const NexusReportTextOptions *options, const char *text, uint32 maximum, uint32 *out_width) {
  uint_large index = 0U;
  uint_large size  = nexus_strings_string_length_get(text);
  uint32     width = 0U;

  while (index < size) {
    uint32 codepoint;
    uint32 consumed = nexus_strings_utf8_decode((const byte *)text + index, size - index, &codepoint);
    uint32 glyph    = n_report_glyph_width(options, codepoint);

    if (glyph > maximum - width) {
      break;
    }

    width += glyph;
    index += consumed;
  }

  *out_width = width;

  return index;
}

static NexusError *n_report_spaces(NexusReportWriter *writer, uint32 count) {
  static const char blanks[] = "                                ";

  while (count != 0U) {
    uint32 part = count > 32U ? 32U : count;

    N_REPORT_TRY(nexus_report_writer_write(writer, (const byte *)blanks, part));
    count -= part;
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

static NexusError *n_report_table_line(NexusReportWriter *writer, const NexusReportTextOptions *options, uint32 depth,
                                       const NexusReportColumnDescriptor *columns, const NReportTextColumn *layout, uint32 count,
                                       const NReportTextCell *cells, const char *text, uint_large *positions, boolean header) {
  boolean more;

  do {
    uint32 column;
    uint32 visible = 0U;

    more = FALSE;
    N_REPORT_TRY(n_report_indent(writer, depth));

    for (column = 0U; column < count; column++) {
      const char          *content;
      uint32               remaining_width;
      uint32               used_width;
      uint32               maximum;
      uint32               padding;
      uint32               ellipsis = 0U;
      uint_large           prefix;
      NexusReportAlignment alignment;
      NexusReportWrap      wrapping = header ? NRW_WRAP : columns[column].wrapping;

      if (!layout[column].visible) {
        continue;
      }

      if (visible++ != 0U) {
        N_REPORT_TRY(n_report_write_text(writer, "  "));
      }

      content         = text + cells[column].offset + positions[column];
      remaining_width = n_report_width(options, content);
      maximum         = layout[column].width;

      if (wrapping == NRW_TRUNCATE && remaining_width > maximum) {
        ellipsis = maximum < 3U ? maximum : 3U;
      }

      prefix = n_report_prefix(options, content, maximum - ellipsis, &used_width);

      if (prefix == 0U && content[0] != '\0' && wrapping == NRW_WRAP) {
        return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_RENDER, "A display glyph cannot fit the selected table width");
      }

      padding   = maximum - used_width - ellipsis;
      alignment = header ? NRA_LEFT : cells[column].alignment;

      if (alignment == NRA_RIGHT) {
        N_REPORT_TRY(n_report_spaces(writer, padding));
      } else if (alignment == NRA_CENTER) {
        N_REPORT_TRY(n_report_spaces(writer, padding / 2U));
      }

      N_REPORT_TRY(n_report_tone(writer, options, header ? NRT_TITLE : cells[column].tone));

      if (options->theme != NULL && (header || cells[column].emphasis)) {
        N_REPORT_TRY(n_report_write_text(writer, options->theme->emphasis));
      }

      N_REPORT_TRY(nexus_report_writer_write(writer, (const byte *)content, prefix));

      if (ellipsis != 0U) {
        N_REPORT_TRY(nexus_report_writer_write(writer, (const byte *)"...", ellipsis));
      }

      N_REPORT_TRY(n_report_tone(writer, options, NRT_NORMAL));

      if (alignment == NRA_LEFT || alignment == NRA_AUTO) {
        N_REPORT_TRY(n_report_spaces(writer, padding));
      } else if (alignment == NRA_CENTER) {
        N_REPORT_TRY(n_report_spaces(writer, padding - (padding / 2U)));
      }

      if (wrapping == NRW_WRAP) {
        positions[column] += prefix;
        more = more || content[prefix] != '\0';
      } else {
        positions[column] += nexus_strings_string_length_get(content);
      }
    }

    N_REPORT_TRY(n_report_write_text(writer, "\n"));
  } while (more);

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

#define N_REPORT_TABLE_TRY(call)                                                                                                                     \
  do {                                                                                                                                               \
    error = (call);                                                                                                                                  \
    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {                                                                                                 \
      goto cleanup;                                                                                                                                  \
    }                                                                                                                                                \
  } while (0)

static int32 n_report_column_priority_compare(const void *left, const void *right, void *user_data) {
  const NexusReportColumnDescriptor *columns = *(const NexusReportColumnDescriptor *const *)user_data;
  uint32                             a       = *(const uint32 *)left;
  uint32                             b       = *(const uint32 *)right;

  if (columns[a].priority != columns[b].priority) {
    return columns[a].priority < columns[b].priority ? -1 : 1;
  }

  if (a == b) {
    return 0;
  }

  return a < b ? -1 : 1;
}

static NexusError *n_report_table_render(const NexusReport *report, const NReportNode *table, const NexusReportTextOptions *options,
                                         NexusReportWriter *writer, uint32 depth) {
  uint32                             count     = table->view.content.kind == NREK_SERIES ? 4U : table->view.content.column_count;
  uint_large                         row_count = table->view.content.kind == NREK_SERIES ? table->view.content.point_count : table->children;
  NexusReportColumnDescriptor        series_columns[4];
  const NexusReportColumnDescriptor *columns   = table->view.content.columns;
  NexusReportElementID              *rows      = NULL;
  NReportTextColumn                 *layout    = NULL;
  NReportTextCell                   *cells     = NULL;
  uint_large                        *positions = NULL;
  NexusStringBuilder                 text      = nexus_strings_string_builder_create_growable(1024U);
  NexusStringBuilder                 scalar    = nexus_strings_string_builder_create_growable(128U);
  uint32                             column;
  uint_large                         row;
  uint64                             total_width    = 0U;
  uint32                             visible        = 0U;
  NexusDataList                     *optional       = nexus_data_list_create(NEXUS_SIZEOF(uint32), count == 0U ? 1U : count);
  uint_large                         optional_index = 0U;
  NexusError                        *error          = NEXUS_PROGRAM_ERROR_SUCCESS();

  if (count == 0U || row_count >= UINT_LARGE_MAX_VAL / NEXUS_SIZEOF(NReportTextCell) / count) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, "Report table layout exceeds address space");

    goto cleanup;
  }

  if (table->view.content.kind == NREK_SERIES) {
    series_columns[0] = nexus_report_column_make("coordinate", "Coordinate", NRVT_ANY);
    series_columns[1] = nexus_report_column_make("value", "Value", NRVT_ANY);
    series_columns[2] = nexus_report_column_make("lower", "Lower", NRVT_ANY);
    series_columns[3] = nexus_report_column_make("upper", "Upper", NRVT_ANY);
    columns           = series_columns;
  } else if (row_count != 0U) {
    NexusReportElementID id = table->view.first_child;

    rows = (NexusReportElementID *)nexus_memory_allocate(row_count * NEXUS_SIZEOF(*rows));

    for (row = 0U; row < row_count; row++) {
      const NReportNode *node = (const NReportNode *)nexus_data_list_at_const(report->elements, id - 1U);

      rows[row] = id;
      id        = node->view.next_sibling;
    }
  }

  layout    = (NReportTextColumn *)nexus_memory_allocate((uint_large)count * NEXUS_SIZEOF(*layout));
  positions = (uint_large *)nexus_memory_allocate((uint_large)count * NEXUS_SIZEOF(*positions));
  cells     = (NReportTextCell *)nexus_memory_allocate((row_count + 1U) * count * NEXUS_SIZEOF(*cells));
  nexus_memory_bytes_clear(layout, (uint_large)count * NEXUS_SIZEOF(*layout));

  for (column = 0U; column < count; column++) {
    real64           maximum     = 0.0;
    NexusReportValue scale_value = nexus_report_value_null();

    layout[column].visible = columns[column].visible;

    if (!columns[column].visible || columns[column].scaling != NRSP_COLUMN) {
      continue;
    }

    for (row = 0U; row < row_count; row++) {
      NexusReportValue        series_values[4];
      const NexusReportValue *values;
      NexusReportValue        value;
      real64                  magnitude;
      boolean                 summary;

      values = n_report_row_values(report, table, rows, row, series_values, &summary);
      value  = n_report_column_value(&values[column], &columns[column], NULL);

      if (value.type < NRVT_INT64 || value.type > NRVT_REAL64) {
        continue;
      }

      magnitude = n_report_numeric(&value) * value.unit.multiplier;
      magnitude = magnitude < 0.0 ? -magnitude : magnitude;

      if (scale_value.type != NRVT_NULL && ((scale_value.unit.basis != value.unit.basis) ||
                                            !nexus_strings_string_equals(scale_value.unit.symbol == NULL ? "" : scale_value.unit.symbol,
                                                                         value.unit.symbol == NULL ? "" : value.unit.symbol) ||
                                            !nexus_strings_string_equals(scale_value.unit.denominator == NULL ? "" : scale_value.unit.denominator,
                                                                         value.unit.denominator == NULL ? "" : value.unit.denominator))) {
        error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_RENDER, "Common scaling requires compatible column units");

        goto cleanup;
      }

      scale_value = value;

      if (nexus_real_is_finite(magnitude) && magnitude > maximum) {
        maximum = magnitude;
      }
    }

    if (scale_value.type != NRVT_NULL) {
      n_report_scale(maximum, &scale_value, &layout[column].scale, &layout[column].prefix);
    }
  }

  for (row = 0U; row <= row_count; row++) {
    NexusReportValue        series_values[4];
    const NexusReportValue *values  = NULL;
    boolean                 summary = FALSE;

    if (row != 0U) {
      values = n_report_row_values(report, table, rows, row - 1U, series_values, &summary);
    }

    for (column = 0U; column < count; column++) {
      NReportTextCell *cell    = &cells[(row * count) + column];
      uint32           maximum = columns[column].maximum_width == 0U ? options->column_width : columns[column].maximum_width;
      NexusReportValue value;
      uint32           width;
      byte             terminator = 0U;

      cell->offset    = nexus_strings_string_builder_length_get(&text);
      cell->width     = 0U;
      cell->tone      = NRT_NORMAL;
      cell->emphasis  = FALSE;
      cell->alignment = NRA_LEFT;

      if (!layout[column].visible) {
        N_REPORT_TABLE_TRY(nexus_strings_string_builder_append_bytes(&text, &terminator, 1U));

        continue;
      }

      if (row == 0U) {
        value = nexus_report_value_text(columns[column].heading);
      } else {
        value = n_report_column_value(&values[column], &columns[column], &layout[column]);

        if (value.type == NRVT_NULL) {
          value = nexus_report_value_text(columns[column].missing_text == NULL ? "unavailable" : columns[column].missing_text);
        }
      }

      N_REPORT_TABLE_TRY(n_report_value_format(&value, &scalar));
      N_REPORT_TABLE_TRY(n_report_safe_text(&text, nexus_strings_string_builder_string_get(&scalar), FALSE));
      N_REPORT_TABLE_TRY(nexus_strings_string_builder_append_bytes(&text, &terminator, 1U));
      width           = n_report_width(options, text.buffer + cell->offset);
      cell->width     = width;
      cell->tone      = summary ? NRT_TITLE : value.style.tone;
      cell->emphasis  = summary || value.style.emphasis;
      cell->alignment = value.style.alignment;

      if (cell->alignment == NRA_AUTO) {
        cell->alignment = value.type >= NRVT_INT64 && value.type <= NRVT_REAL64 ? NRA_RIGHT : NRA_LEFT;
      }

      if (maximum < columns[column].minimum_width) {
        maximum = columns[column].minimum_width;
      }

      if (columns[column].wrapping != NRW_PRESERVE && width > maximum) {
        width = maximum;
      }

      if (width > layout[column].width) {
        layout[column].width = width;
      }
    }
  }

  for (column = 0U; column < count; column++) {
    if (layout[column].visible) {
      if (layout[column].width < columns[column].minimum_width) {
        layout[column].width = columns[column].minimum_width;
      }

      if (layout[column].width == 0U) {
        layout[column].width = 1U;
      }

      total_width += layout[column].width;
      visible++;

      if (columns[column].optional) {
        (void)nexus_data_list_append(optional, &column);
      }
    }
  }

  total_width += visible == 0U ? 0U : ((uint64)visible - 1U) * 2U;
  total_width += (uint64)depth * 2U;

  nexus_data_list_sort(optional, n_report_column_priority_compare, (void *)&columns);

  while (total_width > options->width) {
    uint32 victim = UINT32_MAX_VAL;

    if (optional_index < nexus_data_list_length_get(optional)) {
      victim = *(const uint32 *)nexus_data_list_at_const(optional, optional_index++);
    }

    if (victim == UINT32_MAX_VAL) {
      /* Required columns retain identity; wrap/truncate them within the remaining width. */
      boolean shrunk = FALSE;

      for (column = 0U; column < count && total_width > options->width; column++) {
        uint32 minimum = columns[column].minimum_width > 0U ? columns[column].minimum_width : 1U;

        if (layout[column].visible && columns[column].wrapping != NRW_PRESERVE && layout[column].width > minimum) {
          layout[column].width--;
          total_width--;
          shrunk = TRUE;
        }
      }

      if (!shrunk) {
        error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_RENDER, "Required table columns cannot fit output width");

        goto cleanup;
      }
    } else {
      layout[victim].visible = FALSE;
      total_width -= layout[victim].width + (visible > 1U ? 2U : 0U);
      visible--;
    }
  }

  if (visible != 0U) {
    boolean grouped = FALSE;

    for (column = 0U; column < count; column++) {
      grouped = grouped || (layout[column].visible && columns[column].group != NULL && columns[column].group[0] != '\0');
    }

    if (grouped) {
      uint32 displayed = 0U;

      N_REPORT_TABLE_TRY(n_report_indent(writer, depth));

      for (column = 0U; column < count;) {
        uint32      width = 0U;
        uint32      span;
        uint32      next;
        uint_large  prefix;
        const char *group;

        if (!layout[column].visible) {
          column++;
          continue;
        }

        group = columns[column].group == NULL ? "" : columns[column].group;
        span  = layout[column].width;
        next  = column + 1U;

        while (next < count) {
          if (layout[next].visible) {
            if (!nexus_strings_string_equals(group, columns[next].group == NULL ? "" : columns[next].group)) {
              break;
            }

            span += 2U + layout[next].width;
          }

          next++;
        }

        if (displayed++ != 0U) {
          N_REPORT_TABLE_TRY(n_report_write_text(writer, "  "));
        }

        nexus_strings_string_builder_reset(&scalar);
        N_REPORT_TABLE_TRY(n_report_safe_text(&scalar, group, FALSE));
        prefix = n_report_prefix(options, nexus_strings_string_builder_string_get(&scalar), span, &width);
        N_REPORT_TABLE_TRY(n_report_tone(writer, options, NRT_MUTED));
        N_REPORT_TABLE_TRY(nexus_report_writer_write(writer, (const byte *)scalar.buffer, prefix));
        N_REPORT_TABLE_TRY(n_report_tone(writer, options, NRT_NORMAL));
        N_REPORT_TABLE_TRY(n_report_spaces(writer, span - width));
        column = next;
      }

      N_REPORT_TABLE_TRY(n_report_write_text(writer, "\n"));
    }
  }

  for (row = 0U; row <= row_count; row++) {
    if (row != 0U && table->view.content.kind == NREK_TABLE) {
      const NReportNode *source = (const NReportNode *)nexus_data_list_at_const(report->elements, rows[row - 1U] - 1U);

      if (source->view.content.summary) {
        N_REPORT_TABLE_TRY(n_report_indent(writer, depth));
        N_REPORT_TABLE_TRY(n_report_write_text(writer, "-- summary --\n"));
      }
    }

    nexus_memory_bytes_clear(positions, (uint_large)count * NEXUS_SIZEOF(*positions));
    N_REPORT_TABLE_TRY(n_report_table_line(writer, options, depth, columns, layout, count, cells + (row * count), text.buffer, positions, row == 0U));

    if (row == 0U) {
      uint32 displayed = 0U;

      N_REPORT_TABLE_TRY(n_report_indent(writer, depth));

      for (column = 0U; column < count; column++) {
        uint32 dash;

        if (!layout[column].visible) {
          continue;
        }

        if (displayed++ != 0U) {
          N_REPORT_TABLE_TRY(n_report_write_text(writer, "  "));
        }

        for (dash = 0U; dash < layout[column].width; dash++) {
          N_REPORT_TABLE_TRY(n_report_write_text(writer, "-"));
        }
      }

      N_REPORT_TABLE_TRY(n_report_write_text(writer, "\n"));
    }
  }

cleanup:
  nexus_data_list_destroy(optional);

  if (rows != NULL) {
    nexus_memory_deallocate(rows);
  }

  if (layout != NULL) {
    nexus_memory_deallocate(layout);
  }

  if (positions != NULL) {
    nexus_memory_deallocate(positions);
  }

  if (cells != NULL) {
    nexus_memory_deallocate(cells);
  }

  nexus_strings_string_builder_destroy(&text);
  nexus_strings_string_builder_destroy(&scalar);

  return error;
}

static NexusError *n_report_plain_element(const NexusReport *report, const NReportNode *node, const NexusReportTextOptions *options,
                                          NexusReportWriter *writer, uint32 depth, NexusStringBuilder *scratch) {
  const NexusReportElementDescriptor *content = &node->view.content;
  uint_large                          index;

  nexus_strings_string_builder_reset(scratch);

  if (content->kind == NREK_TABLE || content->kind == NREK_SERIES) {
    if (content->text != NULL) {
      N_REPORT_TRY(n_report_indent(writer, depth));
      N_REPORT_TRY(n_report_safe_text(scratch, content->text, FALSE));
      N_REPORT_TRY(n_report_write_text(writer, scratch->buffer));
      N_REPORT_TRY(n_report_write_text(writer, "\n"));
    }

    return n_report_table_render(report, node, options, writer, depth);
  }

  N_REPORT_TRY(n_report_indent(writer, depth));

  if (content->kind == NREK_SEPARATOR) {
    return n_report_write_text(writer, "---\n");
  }

  if (content->kind == NREK_ITEM && content->parent != 0U) {
    const NReportNode *parent = (const NReportNode *)nexus_data_list_at_const(report->elements, content->parent - 1U);

    if (parent->view.content.ordered) {
      N_REPORT_TRY(nexus_strings_string_builder_append_formatted(scratch, "%u. ", node->ordinal));
    } else {
      N_REPORT_TRY(nexus_strings_string_builder_append(scratch, "- "));
    }
  }

  if (content->kind == NREK_NOTICE) {
    N_REPORT_TRY(nexus_strings_string_builder_append(
        scratch, content->style.tone == NRT_NEGATIVE ? "ERROR: " : (content->style.tone == NRT_WARNING ? "WARNING: " : "NOTE: ")));
  }

  N_REPORT_TRY(n_report_safe_text(scratch, content->text, content->kind == NREK_LITERAL || content->kind == NREK_PARAGRAPH));
  N_REPORT_TRY(n_report_tone(writer, options, content->kind == NREK_SECTION || content->kind == NREK_FIELD_GROUP ? NRT_TITLE : content->style.tone));

  if (content->style.emphasis && options->theme != NULL) {
    N_REPORT_TRY(n_report_write_text(writer, options->theme->emphasis));
  }

  N_REPORT_TRY(nexus_report_writer_write(writer, (const byte *)nexus_strings_string_builder_string_get(scratch), scratch->length));
  N_REPORT_TRY(n_report_tone(writer, options, NRT_NORMAL));

  for (index = 0U; index < content->value_count; index++) {
    N_REPORT_TRY(n_report_write_text(writer, index == 0U ? ": " : ", "));
    N_REPORT_TRY(n_report_value_format(&content->values[index], scratch));
    N_REPORT_TRY(n_report_tone(writer, options, content->values[index].style.tone));

    if (content->values[index].style.emphasis && options->theme != NULL) {
      N_REPORT_TRY(n_report_write_text(writer, options->theme->emphasis));
    }

    N_REPORT_TRY(n_report_write_text(writer, scratch->buffer));
    N_REPORT_TRY(n_report_tone(writer, options, NRT_NORMAL));
  }

  return n_report_write_text(writer, "\n");
}

NexusError *nexus_report_render_plain(const NexusReport *report, const void *text_options, NexusReportWriter *writer) {
  NexusReportTextOptions options = text_options == NULL ? nexus_report_text_options_default() : *(const NexusReportTextOptions *)text_options;
  NexusDataList         *stack   = nexus_data_list_create(NEXUS_SIZEOF(NexusReportElementID) + NEXUS_SIZEOF(uint_large), 16U);
  NexusStringBuilder     scratch = nexus_strings_string_builder_create_growable(256U);
  NexusReportElementID   current = 0U;
  uint_large             depth   = 0U;
  NexusError            *error   = NEXUS_PROGRAM_ERROR_SUCCESS();

  NEXUS_PROGRAM_PRECONDITION(report != NULL && writer != NULL && writer->write != NULL, "report and writer are required");
  current = report->first_child;

  if (options.width == 0U || options.column_width == 0U || options.depth_limit == 0U) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_RENDER, "Plain-text rendering requires positive layout budgets");
  }

  while (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && current != 0U) {
    const NReportNode *node = (const NReportNode *)nexus_data_list_at_const(report->elements, current - 1U);

    if (depth > options.depth_limit) {
      error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_REPORT_ERROR_RENDER, "Report exceeds renderer depth limit");

      break;
    }

    error = n_report_plain_element(report, node, &options, writer, (uint32)depth, &scratch);

    if (node->view.first_child != 0U && node->view.content.kind != NREK_TABLE) {
      uint_large frame[2];

      frame[0] = node->view.next_sibling;
      frame[1] = depth;
      (void)nexus_data_list_append(stack, frame);
      current = node->view.first_child;
      depth++;
    } else {
      current = node->view.next_sibling;
    }

    while (current == 0U && nexus_data_list_length_get(stack) != 0U) {
      uint_large frame[2];

      (void)nexus_data_list_pop(stack, frame);
      current = frame[0];
      depth   = frame[1];
    }
  }

  nexus_data_list_destroy(stack);
  nexus_strings_string_builder_destroy(&scratch);

  return error;
}
