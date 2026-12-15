<script setup lang="ts">
import { ref, watch } from "vue";
import { airports, type RecordRow } from "./service";
const code = defineModel<string>({ required: true });
defineProps<{ label: string }>();
const results = ref<RecordRow[]>([]),
  open = ref(false),
  text = ref(code.value),
  name = ref("");
let seq = 0;
async function find(s: string) {
  const stamp = ++seq;
  results.value = [];
  name.value = "";
  try {
    const rows = s.trim() ? await airports(s.trim()) : [];
    if (stamp !== seq) return;
    results.value = rows.slice(0, 6);
    name.value = rows.find((a) => a.code === s.toUpperCase())?.name || "";
  } catch {
    if (stamp === seq) results.value = [];
  }
}
watch(
  code,
  (c) => {
    text.value = c;
    find(c);
  },
  { immediate: true },
);
function input(e: Event) {
  text.value = (e.target as HTMLInputElement).value;
  open.value = true;
  find(text.value);
}
function choose(c: string) {
  code.value = c;
  text.value = c;
  open.value = false;
  find(c);
}
function close() {
  if (open.value)
    choose(
      /^[A-Za-z]{3}$/.test(text.value.trim())
        ? text.value.trim().toUpperCase()
        : results.value[0]?.code || text.value.trim().toUpperCase(),
    );
}
</script>
<template>
  <div class="field">
    <span>{{ label }}</span>
    <div class="pick">
      <input
        :aria-label="label"
        :value="text"
        placeholder="城市或代码"
        @input="input"
        @focus="
          open = true;
          ($event.target as HTMLInputElement).select();
        "
        @blur="close"
        @keydown.enter.prevent="close"
        @keydown.esc="choose(code)"
        autocomplete="off"
        maxlength="45"
      />
      <small v-if="!open">{{ name }}</small>
    </div>
    <div v-if="open && results.length" class="options">
      <button
        type="button"
        v-for="a in results"
        :key="a.code"
        @mousedown.prevent
        @click="choose(a.code)"
      >
        <b>{{ a.code }}</b>{{ a.name }}
      </button>
    </div>
  </div>
</template>
