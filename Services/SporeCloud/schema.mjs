const int32 = { type: "integer", minimum: 0, maximum: 2147483647 };
const fields = ["stage", "endings", "refugeBits", "whisperBits", "regionBits", "skillBits", "storyBits"];

export const saveSchema = {
  $schema: "https://json-schema.org/draft/2020-12/schema",
  type: "object",
  required: [...fields, "needsDuel"],
  additionalProperties: false,
  properties: {
    ...Object.fromEntries(fields.map(name => [name, int32])),
    needsDuel: { type: "boolean" }
  }
};

export function exact(value, keys) {
  return value !== null && typeof value === "object" && !Array.isArray(value)
    && Object.keys(value).length === keys.length && keys.every(k => Object.hasOwn(value, k));
}

export function validInt(n) {
  return Number.isInteger(n) && n >= int32.minimum && n <= int32.maximum;
}

export function validSave(save) {
  return exact(save, saveSchema.required) && fields.every(k => validInt(save[k]))
    && typeof save.needsDuel === "boolean";
}
