function createXmlHttpObject() {
    return new XMLHttpRequest();
}

async function load() {
    try {
        const [jsonResponse1, jsonResponse2] = await Promise.all([
            fetchJson('/c.json'),
            fetchJson('/config.json')
        ]);

        loadBlock(jsonResponse1);
        loadBlock2(jsonResponse2);
        updateDbUrls();
    } catch (error) {
        console.error('Error loading data:', error);
    }
}

function fetchJson(url) {
    return new Promise((resolve, reject) => {
        const xhr = createXmlHttpObject();
        xhr.open('GET', url, true);
        xhr.onload = function() {
            if (xhr.status === 200) {
                resolve(JSON.parse(xhr.responseText));
            } else {
                reject(new Error(`Failed to load ${url}: ${xhr.statusText}`));
            }
        };
        xhr.onerror = function() {
            reject(new Error(`Network error while loading ${url}`));
        };
        xhr.send();
    });
}

function loadBlock(data2) {
    // Заменяем в body
    let new_string = document.getElementsByTagName('body')[0].innerHTML;
    for (let key in data2) {
        new_string = new_string.replace(new RegExp('{{' + key + '}}', 'g'), data2[key]);
    }
    document.getElementsByTagName('body')[0].innerHTML = new_string;

    // Заменяем в title
    let currentTitle = document.title;
    for (let key in data2) {
        currentTitle = currentTitle.replace(new RegExp('{{' + key + '}}', 'g'), data2[key]);
    }
    document.title = currentTitle;
}

function loadBlock2(data222) {
    let new_string2 = document.getElementsByTagName('body')[0].innerHTML;
    for (let key2 in data222) {
        new_string2 = new_string2.replace(new RegExp('{{' + key2 + '}}', 'g'), data222[key2]);
    }
    document.getElementsByTagName('body')[0].innerHTML = new_string2;
}

window.onload = load;