#pragma once

#include <assert.h>
#include <stdlib.h>
#include <new>
#include <type_traits>
#include <utility>

#define DEF_CAP 8

template<typename T>
class Array final{
	public:
		class Iterator{
			public:
				const T& get() const;
				void set(const T& value);
				void next();
				bool hasNext() const;

			private:
				friend class Array;

				Iterator(Array* arr, int index, int step);

				Array* arr;
				int index;
				int step;
		};

		class ConstIterator{
			public:
				const T& get() const;
				void next();
				bool hasNext() const;

			private:
				friend class Array;

				ConstIterator(const Array* arr, int index, int step);

				const Array* arr;
				int index;
				int step;
		};

		Array();
		explicit Array(int capacity);
		Array(const Array& other);
		Array(Array&& other) noexcept;
		~Array();

		Array& operator=(const Array& other);
		Array& operator=(Array&& other) noexcept;

		int insert(const T& value);
		int insert(int index, const T& value);
		void remove(int index);

		const T& operator[](int index) const;
		T& operator[](int index);

		int size() const;

		Iterator iterator();
		ConstIterator iterator() const;
		Iterator reverseIterator();
		ConstIterator reverseIterator() const;

	private:
		static void moveElement(T* dst, T* src);

		T* data;
		int len;
		int cap;
};

// Мув-функция
template<typename T>
void Array<T>::moveElement(T* dst, T* src){
	// Объект типа Т можно мувать?
	if constexpr (std::is_move_constructible_v<T>)
		// Муваем на заданное место
		new (dst) T(std::move(*src));
	else
		// Блин, тогда делаем копию
		new (dst) T(*src);
		
	// Чистим сурс
	src->~T();
}

// Конструктор (пустой)
template<typename T>
// Вызываем конструктор ниже с деф кап
Array<T>::Array() : Array(DEF_CAP){}

// Конструктор (пустой, заданный объем)
template<typename T>
Array<T>::Array(int capacity) : data(NULL), len(0), cap(capacity){
	// Санити-чек: заданный объем
	assert(capacity>=0);
	
	// Санити-чек: массив пустой?
	if (cap>0){
		// Выделяем место для даты
		data = (T*)malloc(sizeof(T)*cap);
		
		// Проверяем, что дата создалась
		assert(data!=NULL);
	}
}

// Копи-конструктор
template<typename T>
Array<T>::Array(const Array& other) : data(NULL), len(other.len), cap(other.cap){
	// Санити-чек: массив пустой?
	if (cap>0){
		// Выделяем место для даты
		data = (T*)malloc(sizeof(T)*cap);
		
		// Проверяем, что дата создалась
		assert(data!=NULL);
		
		// Вставляем в дату значения из другого массива
		for (int i=0; i<len; ++i) new (data+i) T(other.data[i]);
	}
}

// Мув-конструктор
template<typename T>
Array<T>::Array(Array&& other) noexcept : data(other.data), len(other.len), cap(other.cap){
	// Чистим дату старого массива
	other.data = NULL;
	other.len = 0;
	other.cap = 0;
}

// Деструктор
template<typename T>
Array<T>::~Array(){
	// Чистим дату массива
	for (int i=0; i<len; ++i) data[i].~T();
	free(data);
}

// Присваивание (read указатель)
template<typename T>
Array<T>& Array<T>::operator=(const Array& other){
	// Санити-чек: массивы разные?
	if (this == &other) return *this;

	// Объявляем ньюдата
	T* new_data = NULL;
	
	// Санити-чек: массив пустой?
	if (other.cap>0){
		// Пишем ньюдата с размером массива
		new_data = (T*)malloc(sizeof(T)*other.cap);
		
		// Проверяем, что ньюдата создалась
		assert(new_data != NULL);
		
		// Копируем значения
		for (int i=0; i<other.len; ++i) new (new_data+i) T(other.data[i]);
	}
	
	// Удаляем старую дату
	for (int i=0; i<len; ++i) data[i].~T();
	free(data);

	// Пишем ньюдата
	data = new_data;
	len = other.len;
	cap = other.cap;
	
	// Возращаем указатель на наш новый массив
	return *this;
}

// Присваивание (write указатель)
template<typename T>
Array<T>& Array<T>::operator=(Array&& other) noexcept{
	// Санити-чек: массивы разные?
	if (this == &other) return *this;

	// Уничтожаем имеющуюся дату
	for (int i=0; i<len; ++i) data[i].~T();
	free(data);

	// Копируем значения из другого массива
	data = other.data;
	len = other.len;
	cap = other.cap;
	
	// Чистим другой массив
	other.data = NULL;
	other.len = 0;
	other.cap = 0;
	
	// Возращаем указатель на наш новый массив
	return *this;
}

// Вставка значения в конец
template<typename T>
int Array<T>::insert(const T& value){
	// Вызываем главную вставку
	return insert(len, value);
}

// Вставка значения по индексу
template<typename T>
int Array<T>::insert(int index, const T& value){
	// Санити-чек: проверяем границы массива
	assert(index >= 0 && index <= len);

	// Место кончилось?
	if (len == cap){
		// Добавляем х2 места, либо делаем DEF_CAP для пустого массива
		int new_cap = cap>0 ? cap*2 : DEF_CAP;
		
		// Маллокаем ньюдата, чтобы не перезаписывать старую
		T* new_data = (T*)malloc(sizeof(T)*new_cap);
		
		// Проверяем, что ньюдата создалась
		assert(new_data != NULL);

		// Создаем элемент по адресу в ньюдата
		new (new_data+index) T(value);
		
		// Перемещаем элементы [0 .. index] в ньюдата
		for (int i=0; i<index; ++i) moveElement(new_data+i, data+i);
		
		// Перемещаем элементы [index .. len] в ньюдата, со сдвигом на единичку
		for (int i=index; i<len; ++i) moveElement(new_data+i+1, data+i);

		// Чистим старую дату
		free(data);
		
		// Задаем обновленные параметры
		data = new_data;
		cap = new_cap;
		
		// Добавляем к длине массива
		++len;
		
		// Возвращаем индекс элемента, если понадобится
		return index;
	}

	// Вставляем в конец?
	if (index == len)
		// Супер, просто выделяем место в конце
		new (data+len) T(value);
	else{
		// Делаем копию перед дальнейшими действиями
		T tmp(value);
		
		// Двигаем элементы [len .. index] вправо на единичку
		for (int i=len; i>index; --i) moveElement(data+i, data+i-1);
		
		// Объект типа Т можно мувать?
		if constexpr (std::is_move_constructible_v<T>) 
			// Муваем из темп на новое место
			new (data+index) T(std::move(tmp));
		else
			// Блин, тогда делаем копию темп
			new (data+index) T(tmp);
	}

	// Добавляем к длине массива
	++len;
	
	// Возвращаем индекс элемента, если понадобится
	return index;
}

// Удаление значения по индексу
template<typename T>
void Array<T>::remove(int index) {
	// Санити-чек: проверяем границы массива
	assert(index >= 0 && index < len);

	// Вызываем деструктор по индексу
	data[index].~T();
	
	// Сдвигаем [index .. len] влево на единичку
	for (int i = index; i < len - 1; ++i) moveElement(data + i, data + i + 1);
	
	// Убавляем у длины массива
	--len;
}

// Поиск элемента по индексу (конст)
template<typename T>
const T& Array<T>::operator[](int index) const {
	// Санити-чек: проверяем границы массива
	assert(index >= 0 && index < len);
	// Возвращаем элемент
	return data[index];
}

// Поиск элемента по индексу
template<typename T>
T& Array<T>::operator[](int index) {
	// Санити-чек: проверяем границы массива
	assert(index >= 0 && index < len);
	// Возвращаем элемент
	return data[index];
}

// Размер массива
template<typename T>
int Array<T>::size() const {
	// Возвращаем размер
	return len;
}



// Итераторы
template<typename T>
typename Array<T>::Iterator Array<T>::iterator() {
	return Iterator(this, 0, 1);
}

template<typename T>
typename Array<T>::Iterator Array<T>::reverseIterator() {
	return Iterator(this, len-1, -1);
}

// Функции
	template<typename T>
	Array<T>::Iterator::Iterator(Array* arr, int index, int step) : arr(arr), index(index), step(step) {}

	template<typename T>
	const T& Array<T>::Iterator::get() const {
		assert(hasNext());
		return (*arr)[index];
	}

	template<typename T>
	void Array<T>::Iterator::set(const T& value) {
		assert(hasNext());
		(*arr)[index] = value;
	}

	template<typename T>
	void Array<T>::Iterator::next() {
		index += step;
	}

	template<typename T>
	bool Array<T>::Iterator::hasNext() const{
		return index >= 0 && index < arr->len;
	}



// Конст-итераторы
template<typename T>
typename Array<T>::ConstIterator Array<T>::iterator() const {
	return ConstIterator(this, 0, 1);
}

template<typename T>
typename Array<T>::ConstIterator Array<T>::reverseIterator() const {
	return ConstIterator(this, len-1, -1);
}

// Функции
	template<typename T>
	Array<T>::ConstIterator::ConstIterator(const Array* arr, int index, int step) : arr(arr), index(index), step(step) {}

	template<typename T>
	const T& Array<T>::ConstIterator::get() const{
		assert(hasNext());
		return (*arr)[index];
	}

	template<typename T>
	void Array<T>::ConstIterator::next(){
		index += step;
	}

	template<typename T>
	bool Array<T>::ConstIterator::hasNext() const{
		return index >= 0 && index < arr->len;
	}