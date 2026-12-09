const translationMap = {
    "connect_to_passman_device": {
        "ru": "",
        "en": ""
    },
    "or": {
        "ru": "или",
        "en": "or"
    },
    "Upload firmware": {
        "ru": "",
        "en": ""
    }
};

export let locale = "en";

export function translate(key) {
    if (!translationMap[key] || (translationMap[key] && !translationMap[key][locale])){
        return key;
    }
    return translationMap[key][locale];
}