# IDF 6 moved the built-in json component to espressif/cjson. Preserve the
# upstream legacy component requirement using only the official target.
idf_component_register(REQUIRES cjson)
