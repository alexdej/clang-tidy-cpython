#include <Python.h>

// Correct: METH_VARARGS expects (PyObject *self, PyObject *args)
static PyObject *correct_varargs(PyObject *self, PyObject *args) {
    Py_RETURN_NONE;
}

// Correct: METH_VARARGS | METH_KEYWORDS expects (self, args, kwargs)
static PyObject *correct_kwargs(PyObject *self, PyObject *args, PyObject *kwargs) {
    Py_RETURN_NONE;
}

// BUG: METH_KEYWORDS flag but only 2 params (missing kwargs)
static PyObject *wrong_kwargs(PyObject *self, PyObject *args) {
    Py_RETURN_NONE;
}

// BUG: METH_NOARGS flag but 3 params
static PyObject *wrong_noargs(PyObject *self, PyObject *args, PyObject *extra) {
    Py_RETURN_NONE;
}

// Good table: correct flags, NULL sentinel
static PyMethodDef good_methods[] = {
    {"correct_varargs", (PyCFunction)correct_varargs, METH_VARARGS, NULL},
    {"correct_kwargs", (PyCFunction)correct_kwargs, METH_VARARGS | METH_KEYWORDS, NULL},
    {NULL, NULL, 0, NULL}
};

// Bad table: wrong flags, missing sentinel
static PyMethodDef bad_methods[] = {
    {"wrong_kwargs", (PyCFunction)wrong_kwargs, METH_VARARGS | METH_KEYWORDS, NULL},
    {"wrong_noargs", (PyCFunction)wrong_noargs, METH_NOARGS, NULL},
};
