const login = document.querySelector('#login');
const workspace = document.querySelector('#workspace');
const assessment = document.querySelector('#assessment');
const result = document.querySelector('#result');
const history = document.querySelector('#history');
const status = document.querySelector('#status');
const logout = document.querySelector('#logout');
let token = '';

function showLogin() {
    token = '';
    login.hidden = false;
    workspace.hidden = true;
    result.hidden = true;
    history.replaceChildren();
}

async function request(path, body) {
    const headers = { 'Content-Type': 'application/json' };
    if (token) headers.Authorization = 'Bearer ' + token;
    const response = await fetch('/api/v1.1/' + path, {
        method: body === undefined ? 'GET' : 'POST',
        headers,
        body: JSON.stringify(body)
    });
    const data = await response.json();
    if (response.status === 401) {
        const expired = Boolean(token);
        showLogin();
        throw new Error(expired ? 'Сессия истекла. Войдите снова.' : 'Проверьте логин и пароль.');
    }
    if (!response.ok) throw new Error(data.error || 'Ошибка запроса');
    return data;
}

function resultList(values, list = document.createElement('ul')) {
    list.replaceChildren(...values.map(value => {
        const item = document.createElement('li');
        item.textContent = value;
        return item;
    }));
    return list;
}

async function refreshHistory() {
    const rows = await request('works/history-individual?limit=10');
    history.replaceChildren(...rows.map(row => {
        const entry = document.createElement('details');
        const title = document.createElement('summary');
        title.textContent = row.datetime + ' · ' + row.result[0];
        entry.append(title, resultList(row.result));
        return entry;
    }));
    if (!rows.length) history.textContent = 'Расчётов пока нет.';
}

async function perform(button, action) {
    status.textContent = '';
    button.disabled = true;
    try {
        await action();
    } catch (error) {
        status.textContent = error.message;
    } finally {
        button.disabled = false;
    }
}

login.addEventListener('submit', event => {
    event.preventDefault();
    perform(event.submitter, async () => {
        const data = await request('auth/login', Object.fromEntries(new FormData(login)));
        token = data.token;
        login.reset();
        login.hidden = true;
        workspace.hidden = false;
        await refreshHistory();
    });
});

assessment.addEventListener('submit', event => {
    event.preventDefault();
    perform(event.submitter, async () => {
        const formData = new FormData(assessment);
        if (formData.get('income') === '') formData.delete('income');
        const values = Object.fromEntries(
            Array.from(formData, ([key, value]) => [key, Number(value)])
        );
        logout.disabled = true;
        try {
            const valuesFromServer = await request('works/calc-individual', values);
            resultList(valuesFromServer, result.querySelector('ul'));
            result.hidden = false;
            await refreshHistory();
        } finally {
            logout.disabled = false;
        }
    });
});

logout.addEventListener('click', () => perform(logout, async () => {
    const calculate = assessment.querySelector('button[type="submit"], button:not([type])');
    calculate.disabled = true;
    try {
        await request('auth/logout', {});
        showLogin();
    } finally {
        calculate.disabled = false;
    }
}));
